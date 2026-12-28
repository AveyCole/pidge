import SwiftUI
import AVFoundation
import UniformTypeIdentifiers
import UserNotifications
#if os(macOS)
import AppKit
#else
import UIKit
#endif

enum Theme:String,CaseIterable {
    case glass = "Glass", classic = "Classic", post = "Post", pocket = "Pocket"
    var colors:[Int] {
        switch self {
        case .glass: return [0xeeeafa,0xfffcf7,0x50378b,0x302947]
        case .classic: return [0xd4d0c8,0xffffff,0x143c85,0x141b34]
        case .post: return [0xf4dfbb,0xfff3d8,0x913e34,0x4c2b25]
        case .pocket: return [0xb1c596,0xe4efc9,0x375948,0x162e25]
        }
    }
    var side:Color { Color(rgb:colors[0]) }
    var paper:Color { Color(rgb:colors[1]) }
    var accent:Color { Color(rgb:colors[2]) }
    var ink:Color { Color(rgb:colors[3]) }
    var radius:CGFloat { self == .glass ? 16 : 3 }
    var design:Font.Design { self == .glass ? .rounded : self == .classic ? .default : .monospaced }
}
struct Pill:ButtonStyle {
    let theme:Theme
    var solid = false
    func makeBody(configuration:Configuration) -> some View {
        configuration.label.font(.system(size:16,weight:.semibold,design:theme.design))
            .padding(.horizontal,12).frame(minHeight:42)
            .foregroundColor(solid ? .white : theme.ink)
            .background(solid ? theme.accent : theme.side)
            .cornerRadius(theme.radius).opacity(configuration.isPressed ? 0.55 : 1)
    }
}
struct Bird:View {
    var body:some View {
        if let url = resource("pigeon","png"), let d = try? Data(contentsOf:url), let img = picture(d) {
            img.resizable().aspectRatio(contentMode:.fit)
        }
    }
}
struct Avatar:View {
    let person:Person
    var body:some View {
        Group {
            if let part = person.avatar.split(separator:",").last,let data = Data(base64Encoded:String(part)),let img = picture(data) {
                img.resizable().scaledToFill()
            } else {
                Text(String(person.name.prefix(1)).uppercased()).font(.headline)
                    .frame(width:40,height:40).background(Color(rgb:palette[person.color]))
            }
        }.frame(width:40,height:40).clipShape(Circle())
    }
}
struct Transfer:FileDocument {
    static var readableContentTypes:[UTType] { [.data] }
    var bytes:Data
    init(_ d:Data) { bytes = d }
    init(configuration:ReadConfiguration) throws { bytes = configuration.file.regularFileContents ?? Data() }
    func fileWrapper(configuration:WriteConfiguration) throws -> FileWrapper { FileWrapper(regularFileWithContents:bytes) }
}
struct Attachment:View {
    @ObservedObject var m:Messenger
    let note:Note
    @State private var player:AVAudioPlayer?
    @State private var file:Transfer?
    @State private var export = false
    @State private var busy = false
    func get(_ save:Bool) async {
        guard !busy,!note.file.isEmpty,note.file.allSatisfy({$0.isHexDigit}) else { return }
        busy = true; defer { busy = false }
        do {
            if file == nil { file = Transfer(try await m.fetch([:],path:"file/"+note.file)) }
            export = save
        } catch { m.error = error.localizedDescription }
    }
    var body:some View {
        if ["wav","m4a","mp3"].contains((note.filename as NSString).pathExtension.lowercased()) {
            Button("Play clip") { Task {
                await get(false)
                if let bytes = file?.bytes { player = try? AVAudioPlayer(data:bytes); player?.play() }
            }}
        }
        Button { Task { await get(true) } } label:{
            if let f = file, note.kind == "photo",let img = picture(f.bytes) {
                img.resizable().scaledToFit().frame(maxWidth:280,maxHeight:190).cornerRadius(10)
            } else { Label(busy ? "Loading…" : note.filename,systemImage:"arrow.down.circle") }
        }.buttonStyle(.plain).task { if note.kind == "photo" { await get(false) } }
        .fileExporter(isPresented:$export,document:file,contentType:.data,defaultFilename:(note.filename as NSString).lastPathComponent) { result in
            if case .failure(let e) = result { m.error = e.localizedDescription }
        }
    }
}
struct Conversation:View {
    @ObservedObject var m:Messenger
    let t:Theme
    @AppStorage("size") var size = 19.0
    @State private var attach = false
    @State private var selected:URL?
    @State private var destination = ""
    @State private var confirm = false
    @State private var upload:[String:Any] = [:]
    @State private var clear = false
    @State private var focusDraft = false
    @FocusState private var focused:Bool
    func send() {
        guard !m.draft.trimmingCharacters(in:.whitespacesAndNewlines).isEmpty else { return }
        Task { await m.perform("send",["text":m.draft]) }
    }
    func prepare(_ url:URL) throws {
        let ok = url.startAccessingSecurityScopedResource()
        defer { if ok { url.stopAccessingSecurityScopedResource() } }
        let photo = UTType(filenameExtension:url.pathExtension)?.conforms(to:.image) == true
        let limit = photo ? 32000000 : 8388608
        guard (try url.resourceValues(forKeys:[.fileSizeKey]).fileSize ?? Int.max) <= limit else { throw Failure.problem("Choose a smaller file (8 MB) or photo (32 MB).") }
        let raw = try Data(contentsOf:url)
        let bytes = photo ? try jpeg(raw,size:1600) : raw
        guard bytes.count <= 8388608,!bytes.isEmpty else { throw Failure.problem("Choose a file between 1 byte and 8 MB.") }
        let filename = photo ? String(url.deletingPathExtension().lastPathComponent.prefix(80))+".jpg" : String(url.lastPathComponent.prefix(90))
        upload = ["photo":photo,"file":bytes.base64EncodedString(),"filename":filename,"text":m.draft]
        destination = m.room; confirm = true
    }
    var header:some View {
        HStack {
            VStack(alignment:.leading) {
                Text(m.name(m.room)).font(.title2.bold()).lineLimit(1)
                Text(m.person(m.room)?.status ?? "Everyone on Pidge").font(.caption)
            }
            Spacer()
            Button { m.clock = true } label:{ Image(systemName:"clock") }.accessibilityLabel("Clock")
            Menu {
                Button("Send a nudge") { Task { await m.perform("nudge") } }
                Button("Bigger text") { size = min(30,size+2) }
                Button("Smaller text") { size = max(13,size-2) }
                if m.feed?.owner == true && m.room == "plaza" {
                    Button("Clear Lobby",role:.destructive) { clear = true }
                }
            } label:{ Image(systemName:"ellipsis.circle").font(.title2) }.fixedSize()
        }.padding(.horizontal).frame(minHeight:66)
        .alert("Erase all Lobby messages for everyone?",isPresented:$clear) {
            Button("Cancel",role:.cancel) {}
            Button("Erase",role:.destructive) { Task { await m.perform("clear",["confirm":true],to:"plaza") } }
        }
    }
    @State private var effect = ""
    var wallpaper:Color {
        switch m.feed?.wall {
        case "mint": return Color(rgb:0xe1faef)
        case "sky": return Color(rgb:0xe2f0ff)
        case "peach": return Color(rgb:0xffebda)
        case "lilac": return Color(rgb:0xeee4ff)
        default:return .clear
        }
    }
    func styled(_ note:Note) -> Text {
        let s = note.style ?? ""
        let design:Font.Design = s.contains("serif") ? .serif : s.contains("mono") ? .monospaced : t.design
        var body = Text(note.body).font(.system(size:CGFloat(size),design:design))
        if s.contains("bold"){body = body.bold()}
        if s.contains("italic"){body = body.italic()}
        if s.contains("underline"){body = body.underline()}
        if s.contains("plum"){body = body.foregroundColor(Color(rgb:0x70245b))}
        if s.contains("forest"){body = body.foregroundColor(Color(rgb:0x125746))}
        if s.contains("navy"){body = body.foregroundColor(Color(rgb:0x183d73))}
        return body
    }
    func bubble(_ note:Note) -> some View {
        let mine = note.author == m.feed?.id
        return VStack(alignment:mine ? .trailing : .leading,spacing:5) {
            HStack(spacing:7) {
                Text(m.name(note.author)).bold()
                Text(Date(timeIntervalSince1970:Double(note.stamp)),style:.time)
            }.font(.caption).opacity(0.76)
            VStack(alignment:.leading) {
                if !note.body.isEmpty { styled(note).textSelection(.enabled).fixedSize(horizontal:false,vertical:true) }
                if !note.file.isEmpty { Attachment(m:m,note:note) }
            }.padding(12).background(Color(rgb:palette[note.color])).cornerRadius(t.radius)
        }.padding(mine ? .leading : .trailing,44).frame(maxWidth:.infinity,alignment:mine ? .trailing : .leading)
    }
    var log:some View {
        ScrollViewReader { proxy in
            ScrollView {
                LazyVStack(spacing:12) {
                    if m.loadedRoom != m.room { ProgressView() }
                    else if let f = m.feed {
                        if f.messages.isEmpty { Text("No messages yet. Say hello!").padding() }
                        ForEach(f.messages) { note in bubble(note) }
                        if !f.typing.isEmpty {
                            Text(f.typing.joined(separator:", ")+(f.typing.count == 1 ? " is typing…" : " are typing…"))
                                .padding(12).background(t.side).cornerRadius(t.radius).frame(maxWidth:.infinity,alignment:.leading)
                        }
                    }
                    Color.clear.frame(height:1).id("end")
                }.padding()
            }.background(wallpaper)
            .overlay(Group { if !effect.isEmpty { Text(effect).font(.system(size:76)).transition(.scale).allowsHitTesting(false) } })
            .onChange(of:m.feed?.messages.last?.seq) { _ in
                guard let n = m.feed?.messages.last, m.feed?.history != true,
                      abs(Date().timeIntervalSince1970-Double(n.stamp)) < 8,
                      n.kind == "wink" || n.kind == "nudge" else { return }
                withAnimation(.spring()){ effect = n.kind=="nudge" ? "⚡" : n.body=="<3" ? "❤️" : n.body=="Wave!" ? "👋" : "⭐" }
                DispatchQueue.main.asyncAfter(deadline:.now()+1.2){withAnimation{effect=""}}
            }
            .onAppear { proxy.scrollTo("end",anchor:.bottom) }
            .onChange(of:m.feed?.messages.last?.seq) { _ in proxy.scrollTo("end",anchor:.bottom) }
            .onChange(of:m.feed?.typing) { a in if a?.isEmpty == false { proxy.scrollTo("end",anchor:.bottom) } }
        }
    }
    var body:some View {
        VStack(spacing:0) {
            header
            Divider()
            log
            if !focused {
                HStack {
                    Menu("Messenger tools") {
                        Menu("Reactions") {
                            Button("Send a heart") { Task { await m.perform("send",["text":"/wink heart","tool":true]) } }
                            Button("Wave") { Task { await m.perform("send",["text":"/wink wave","tool":true]) } }
                            Button("Send a star") { Task { await m.perform("send",["text":"/wink star","tool":true]) } }
                            Button("Nudge") { Task { await m.perform("nudge") } }
                        }
                        Button("Older messages") { Task { await m.perform("send",["text":"/older","tool":true]) } }
                        Button("Back to live chat") { Task { await m.perform("send",["text":"/live","tool":true]) } }
                        Button("Back online") { Task { await m.perform("send",["text":"/back","tool":true]) } }
                        Button("Appear offline") { Task { await m.perform("send",["text":"/invisible on","tool":true]) } }
                    }.disabled(m.sending)
                    Spacer()
                }.lineLimit(1).padding(.horizontal)
            }
            HStack {
                Button { attach = true } label: { Image(systemName:"paperclip") }.accessibilityLabel("Attach photo or file")
                TextField("Message",text:Binding(get:{m.draft},set:{m.type(String($0.prefix(800)))}))
                    .textFieldStyle(.plain).padding(12).background(Color.white).cornerRadius(t.radius)
                    .focused($focused).onSubmit { send() }
                Button("Send") { send() }.buttonStyle(Pill(theme:t,solid:true)).keyboardShortcut(.return,modifiers:.command)
            }.padding(12).disabled(m.sending)
        }.background(t.paper)
        .fileImporter(isPresented:$attach,allowedContentTypes:[.item]) { result in
            do { try prepare(result.get()) } catch { m.error = error.localizedDescription }
        }.alert("Send \(upload["filename"] as? String ?? "file") to \(m.name(destination))?",isPresented:$confirm) {
            Button("Cancel",role:.cancel) { upload = [:] }
            Button("Send") { if destination == m.room { let payload = upload; upload = [:]; Task { await m.perform("send",payload) } } }
        }
    }
}
