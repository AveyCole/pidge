import SwiftUI
import AVFoundation
import Security
import UserNotifications
import UniformTypeIdentifiers
import ImageIO
#if os(macOS)
import AppKit
#else
import UIKit
#endif

struct Person: Decodable, Identifiable {
    let id, name, away, avatar, status: String
    let color: Int
    let group:String?
    let folded:Bool?
    let buddy: Bool
}
struct Note: Decodable, Identifiable {
    let style:String?
    let seq, stamp, color: Int
    let author, body, file, filename, kind: String
    var id: Int { seq }
}
struct Approval: Decodable, Identifiable {
    let code, name: String
    let device: Bool
    var id: String { code }
}
struct Presence:Decodable {let name:String;let online:Bool}
struct Feed: Decodable {
    let wall:String?
    let changes:[Presence]?
    let history:Bool?
    let id: String
    let people: [Person]
    let messages: [Note]
    let owner: Bool
    let pending: [Approval]
    let typing: [String]
    let latest: [String:Int]
    let dmSeq:Int?
    let dmTyping:Bool?
}
struct Pair: Decodable { let approved: Bool?; let code: String? }
enum Vault {
    static let query: [String:Any] = [kSecClass as String:kSecClassGenericPassword,
        kSecAttrService as String:Bundle.main.bundleIdentifier ?? "Pidge",
        kSecAttrAccount as String:"community.pidge.example.invalid"]
    static func load() -> String {
        var q = query, item: CFTypeRef?
        q[kSecReturnData as String] = true
        guard SecItemCopyMatching(q as CFDictionary,&item) == errSecSuccess,
              let data = item as? Data else { return "" }
        return String(decoding:data,as:UTF8.self)
    }
    static func save(_ s:String) -> Bool {
        var q = query
        q[kSecAttrAccessible as String] = kSecAttrAccessibleWhenUnlockedThisDeviceOnly
        q[kSecValueData as String] = Data(s.utf8)
        let status = SecItemAdd(q as CFDictionary,nil)
        if status == errSecDuplicateItem {
            return SecItemUpdate(query as CFDictionary,[kSecValueData as String:Data(s.utf8)] as CFDictionary) == errSecSuccess
        }
        return status == errSecSuccess
    }
}
enum Failure: LocalizedError {
    case status(Int), problem(String)
    var errorDescription:String? {
        switch self {
        case .problem(let text):return text
        case .status(let s):return [400:"Check your name or message.",401:"Sign in again.",403:"Permission denied.",404:"Name not found.",409:"Name taken. Choose Existing to link it.",410:"Approval expired. Try again.",429:"Please wait a moment.",507:"Server storage is full."][s] ?? "Server error (\(s))"
        }
    }
}
let endpoint = URL(string:"https://pidge.example.invalid/pidge/")!
let palette = [0xffcade,0xffd5b0,0xffed99,0xacecd6,0xb8e1ff,0xddcbff]
extension Color {
    init(rgb:Int) { self.init(red:Double(rgb >> 16)/255,green:Double((rgb >> 8) & 255)/255,blue:Double(rgb & 255)/255) }
}
func resource(_ name:String,_ ext:String) -> URL? { Bundle.main.url(forResource:name,withExtension:ext) }
func picture(_ data:Data) -> Image? {
    #if os(macOS)
    return NSImage(data:data).map { Image(nsImage:$0) }
    #else
    return UIImage(data:data).map { Image(uiImage:$0) }
    #endif
}
func jpeg(_ data:Data, size:Int) throws -> Data {
    let options:[CFString:Any] = [kCGImageSourceCreateThumbnailFromImageAlways:true,kCGImageSourceThumbnailMaxPixelSize:size,kCGImageSourceCreateThumbnailWithTransform:true]
    guard let src = CGImageSourceCreateWithData(data as CFData,nil),
          let image = CGImageSourceCreateThumbnailAtIndex(src,0,options as CFDictionary) else { throw Failure.problem("Choose a readable image.") }
    let out = NSMutableData()
    guard let dest = CGImageDestinationCreateWithData(out,UTType.jpeg.identifier as CFString,1,nil) else { throw Failure.problem("Cannot convert that photo.") }
    CGImageDestinationAddImage(dest,image,[kCGImageDestinationLossyCompressionQuality:0.78] as CFDictionary)
    guard CGImageDestinationFinalize(dest) else { throw Failure.problem("Photo conversion failed.") }
    return out as Data
}
@MainActor final class Messenger: ObservableObject {
    @Published var key = Vault.load()
    @Published var feed:Feed?
    @Published var code = ""
    @Published var error = ""
    @Published var room = "plaza"
    @Published var draft = ""
    @Published var pairing = false
    @Published var sending = false
    @Published var online = false
    @Published var seen = UserDefaults.standard.dictionary(forKey:"seen") as? [String:Int] ?? [:]
    @Published var clock = false
    @Published var activity = Date()
    private var pending = "", polling = false, edit = Date.distantPast, version = 0
    private var drafts:[String:String] = [:]
    private var players:[String:AVAudioPlayer] = [:]
    private let client = URLSession(configuration:.ephemeral)
    var me:Person? { feed?.people.first { $0.id == feed?.id } }
    func person(_ id:String) -> Person? { feed?.people.first { $0.id == id } }
    func name(_ id:String) -> String { id == "plaza" ? "Lobby" : person(id)?.name ?? "Buddy" }
    var unread:[String] { (feed?.latest ?? [:]).filter { $0.value > (seen[$0.key] ?? 0) }.sorted{$0.value > $1.value}.map{$0.key} }
    func play(_ sound:String) {
        guard UserDefaults.standard.bool(forKey:"sounds"), let url = resource(sound,"wav") else { return }
        if let player = try? AVAudioPlayer(contentsOf:url) { players[sound] = player; player.play() }
    }
    func fetch(_ args:[String:Any], path:String = "api") async throws -> Data {
        var req = URLRequest(url:endpoint.appendingPathComponent(path))
        req.timeoutInterval = args["file"] == nil ? 15 : 60
        if !key.isEmpty { req.setValue("Bearer "+key,forHTTPHeaderField:"Authorization") }
        if path == "api" {
            req.httpMethod = "POST"
            req.setValue("application/json",forHTTPHeaderField:"Content-Type")
            req.httpBody = try JSONSerialization.data(withJSONObject:args)
        }
        let (data,response) = try await client.data(for:req)
        let status = (response as? HTTPURLResponse)?.statusCode ?? 0
        guard status == 200 else { throw Failure.status(status) }
        return data
    }
    func pair(_ name:String, existing:Bool) async {
        guard !pairing else { return }
        var bytes = [UInt8](repeating:0,count:32)
        guard SecRandomCopyBytes(kSecRandomDefault,32,&bytes) == errSecSuccess else { error = "Try again."; return }
        let id = bytes.map{String(format:"%02x",$0)}.joined()
        pending = id; pairing = true; error = ""
        defer { if pending == id { cancel() } }
        do {
            var op = "request"
            while pending == id {
                let data = try await fetch(["op":op,"secret":id,"existing":existing,"name":name])
                guard pending == id else { return }
                let reply = try JSONDecoder().decode(Pair.self,from:data)
                if reply.approved == true {
                    guard Vault.save(id) else { throw Failure.problem("Could not save access in Keychain.") }
                    key = id; await sync(); return
                }
                code = reply.code ?? ""; op = "poll"
                try await Task.sleep(nanoseconds:3_000_000_000)
            }
        } catch { if pending == id { self.error = error.localizedDescription } }
    }
    func cancel() { pending = ""; code = ""; pairing = false }
    func open(_ id:String) {
        guard !sending else { return }
        drafts[room] = draft; room = id; draft = drafts[id] ?? ""
        edit = .distantPast; version += 1; activity = Date(); clock = false
        Task { await sync() }
    }
    @Published var loadedRoom = ""
    func type(_ text:String) { draft = text; edit = Date(); activity = Date() }
    func markRead() {
        guard !clock, loadedRoom == room, let seq = feed?.latest[room], seen[room] != seq else { return }
        seen[room] = seq; UserDefaults.standard.set(seen,forKey:"seen")
    }
    func update(_ f:Feed) {
        if let p = f.changes?.first {
            play(p.online ? "received" : "typing")
        }
        if let previous = feed {
            let direct = f.latest.filter { $0.key != "plaza" && $0.value > (previous.latest[$0.key] ?? 0) }.max { $0.value < $1.value }?.key
            let flutter = f.dmTyping == true && previous.dmTyping != true
            if let id = direct ?? ((f.latest["plaza"] ?? 0) > (previous.latest["plaza"] ?? 0) ? "plaza" : nil) {
                play(id == "plaza" ? "received" : "dm-received")
                if UserDefaults.standard.bool(forKey:"notify") {
                    let content = UNMutableNotificationContent()
                    content.title = "Pidge"; content.body = "New message in "+(id == "plaza" ? "Lobby" : f.people.first(where:{$0.id == id})?.name ?? "chat")
                    UNUserNotificationCenter.current().add(UNNotificationRequest(identifier:id,content:content,trigger:nil),withCompletionHandler:nil)
                }
            } else if flutter { play("dm-typing") }
            else if room == "plaza" && loadedRoom == room && !f.typing.isEmpty && previous.typing.isEmpty { play("typing") }
        } else if UserDefaults.standard.object(forKey:"seen") == nil {
            seen = f.latest; UserDefaults.standard.set(seen,forKey:"seen")
        }
        feed = f; loadedRoom = room; online = true; markRead()
    }
    func sync() async {
        guard !polling,!sending,!key.isEmpty else { return }
        polling = true; let v = version
        defer { polling = false; if v != version && !sending { Task { await sync() } } }
        do {
            let data = try await fetch(["op":"sync","to":room,"typing":!draft.isEmpty && Date().timeIntervalSince(edit)<4])
            if version == v { update(try JSONDecoder().decode(Feed.self,from:data)) }
        } catch Failure.status(401) { key = ""; feed = nil; error = "Please link your account again." }
        catch { online = false }
    }
    func perform(_ op:String,_ fields:[String:Any] = [:], to:String? = nil) async {
        guard !sending else { return }
        sending = true; version += 1; error = ""; activity = Date()
        defer { sending = false }
        var args = fields; args["op"] = op; args["to"] = to ?? room
        do {
            let data = try await fetch(args)
            let f = try JSONDecoder().decode(Feed.self,from:data)
            if op == "send" { draft = ""; edit = .distantPast }
            if let id = to, id != room { sending = false; open(id) }
            else { update(f) }
        } catch { self.error = error.localizedDescription }
    }
}
