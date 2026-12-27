import SwiftUI
import UserNotifications
#if os(macOS)
import AppKit
let homeDefault = false
#else
import UIKit
let homeDefault = true
#endif

struct Profile:View {
    @ObservedObject var m:Messenger
    let t:Theme
    @Binding var shown:Bool
    @State var name:String
    @State var away:String
    @State var avatar:String
    @State var color:Int
    @State private var pick = false
    @State private var failure = ""
    @AppStorage("sounds") var sound = true
    @AppStorage("notify") var notify = false
    @AppStorage("homeMode") var wall = homeDefault
    @AppStorage("theme") var theme = Theme.glass.rawValue
    var body:some View {
        ScrollView {
            VStack(alignment:.leading,spacing:15) {
                HStack {
                    Text("Profile").font(.largeTitle.bold())
                    Spacer()
                    Button("Cancel") { shown = false }
                }
                HStack {
                    if let d = Data(base64Encoded:String(avatar.split(separator:",").last ?? "")),let img = picture(d) {
                        img.resizable().scaledToFill().frame(width:64,height:64).clipShape(Circle())
                    }
                    Button("Choose picture") { pick = true }
                    if !avatar.isEmpty { Button("Remove") { avatar = "" } }
                }
                TextField("Screen name",text:$name).padding(10).background(Color.white).cornerRadius(t.radius)
                TextField("Away message",text:$away).padding(10).background(Color.white).cornerRadius(t.radius)
                Text("Message color").bold()
                HStack {
                    ForEach(palette.indices,id:\.self) { i in
                        Button { color = i } label: {
                            Circle().fill(Color(rgb:palette[i])).frame(width:43,height:43)
                                .overlay(Group { if color == i { Image(systemName:"checkmark").foregroundColor(.black) } })
                        }.buttonStyle(.plain).accessibilityLabel(["Rose","Peach","Lemon","Mint","Sky","Lilac"][i])
                    }
                }
                Picker("Theme",selection:$theme) {
                    ForEach(Theme.allCases,id:\.rawValue) { Text($0.rawValue).tag($0.rawValue) }
                }.pickerStyle(.segmented)
                Toggle("Pigeon sounds",isOn:$sound).onChange(of:sound) { if $0 { m.play("received") } }
                Toggle("Message alerts while connected",isOn:$notify).onChange(of:notify) { yes in
                    if yes { Task {
                        let allowed = (try? await UNUserNotificationCenter.current().requestAuthorization(options:[.alert,.sound])) ?? false
                        if !allowed { notify = false; failure = "Enable notifications in Settings." }
                    } }
                }
                Toggle("Household clock after 3 minutes",isOn:$wall)
                Text("The clock shows who has messaged this account. It does not lock your chats.").font(.caption)
                if !failure.isEmpty { Text(failure).foregroundColor(.red) }
                Button("Save profile") {
                    Task {
                        await m.perform("profile",["name":name,"away":away,"avatar":avatar,"color":color])
                        if m.error.isEmpty { shown = false } else { failure = m.error; m.error = "" }
                    }
                }.disabled(m.sending || name.isEmpty || name.count > 16 || away.count > 60).buttonStyle(Pill(theme:t,solid:true))
                Text("Pigeon call by dobroide · CC BY 4.0. Wing sounds by Kinoton · CC0. See Pigeon-Credits.txt in the app.").font(.caption)
            }.padding(25)
        }.frame(minWidth:420,idealWidth:490,minHeight:440,idealHeight:680)
        .background(t.paper).foregroundColor(t.ink).buttonStyle(Pill(theme:t))
        .fileImporter(isPresented:$pick,allowedContentTypes:[.image]) { result in
            do {
                let url = try result.get(),ok = url.startAccessingSecurityScopedResource()
                defer { if ok { url.stopAccessingSecurityScopedResource() } }
                avatar = "data:image/jpeg;base64," + (try jpeg(Data(contentsOf:url),size:128)).base64EncodedString()
            } catch { failure = error.localizedDescription }
        }
    }
}

struct Sidebar:View {
    @ObservedObject var m:Messenger
    let t:Theme
    @State private var search = ""
    @State private var profile = false
    var buddies:[Person] {
        (m.feed?.people ?? []).filter { $0.id != m.feed?.id && (search.isEmpty ? ($0.buddy && $0.folded != true) : $0.name.localizedCaseInsensitiveContains(search)) }
    }
    func row(_ id:String,_ person:Person?) -> some View {
        Button {
            if person?.buddy == false { Task { await m.perform("buddy",to:id) }; search = "" }
            else { m.open(id) }
        } label:{
            HStack {
                if let p = person { Avatar(person:p) }
                else { Image(systemName:"bubble.left.and.bubble.right.fill").frame(width:40,height:40) }
                VStack(alignment:.leading,spacing:4) {
                    if let g = person?.group, !g.isEmpty { Text(g).font(.caption2) }
                    Text(m.name(id)).bold()
                    Text(person.map{$0.away.isEmpty ? $0.status : $0.away} ?? "Public chat").font(.caption)
                }.lineLimit(1)
                Spacer()
                if person?.buddy == false { Image(systemName:"plus.circle") }
                if m.unread.contains(id) { Circle().fill(Color.pink).frame(width:11,height:11) }
            }.padding(9).background(id == m.room ? Color.white : Color.clear).cornerRadius(t.radius).contentShape(Rectangle())
        }.buttonStyle(.plain)
    }
    var body:some View {
        VStack(spacing:12) {
            HStack {
                Bird().frame(width:45,height:45)
                VStack(alignment:.leading) {
                    Text(m.me?.name ?? "Pidge").font(.title3.bold()).lineLimit(1)
                    Text(m.online ? "Online" : "Reconnecting…").font(.caption)
                }
                Spacer()
            }
            TextField("Find a buddy",text:$search).textFieldStyle(.plain).padding(10).background(Color.white).cornerRadius(t.radius)
            ScrollView {
                VStack(alignment:.leading) {
                    ForEach(m.feed?.pending ?? []) { p in
                        VStack(alignment:.leading) {
                            Text((p.device ? "Link device · " : "Join · ")+p.name).bold()
                            Text(p.code).font(.system(.title3,design:.monospaced))
                            HStack {
                                Button("Approve") { Task { await m.perform("approve",["code":p.code]) } }
                                Button("Deny") { Task { await m.perform("deny",["code":p.code]) } }
                            }.buttonStyle(.plain)
                        }.padding(10).background(t.paper).cornerRadius(t.radius)
                    }
                    row("plaza",nil)
                    ForEach(buddies) { p in row(p.id,p) }
                }
            }
            Button("Profile") { profile = true }.buttonStyle(Pill(theme:t,solid:true))
        }.padding(12).background(t.side)
        .sheet(isPresented:$profile) {
            if let p = m.me { Profile(m:m,t:t,shown:$profile,name:p.name,away:p.away,avatar:p.avatar,color:p.color) }
        }
    }
}

struct Gate:View {
    @ObservedObject var m:Messenger
    let t:Theme
    @State var name = homeDefault ? "Home" : ""
    @State var existing = !homeDefault
    var body:some View {
        ScrollView {
            VStack(spacing:20) {
                Bird().frame(width:98,height:98)
                Text(homeDefault ? "Pidge Home" : "Pidge").font(.largeTitle.bold())
                if !m.key.isEmpty {
                    ProgressView()
                    Text("Connecting to Pidge…")
                } else if m.pairing {
                    Text(m.code).font(.system(size:33,weight:.bold,design:.monospaced))
                    Text(existing ? "Approve this code on a device already signed in as \(name)." : "Ask the Pidge owner to approve this code within 10 minutes.")
                    Button("Cancel") { m.cancel() }
                } else {
                    Picker("Account",selection:$existing) {
                        Text("New account").tag(false)
                        Text("Existing").tag(true)
                    }.pickerStyle(.segmented)
                    TextField("Screen name",text:$name).textFieldStyle(.plain).padding().background(Color.white).cornerRadius(t.radius)
                    Text(existing ? "Link this device with your other Pidge chats." : "Use a separate name for a shared display. Anyone here can read its chats.")
                    Button("Connect") { Task { await m.pair(name,existing:existing) } }
                        .disabled(name.isEmpty || name.count>16).buttonStyle(Pill(theme:t,solid:true))
                }
            }.multilineTextAlignment(.center).padding(30).frame(width:420).background(t.paper).cornerRadius(28)
                .frame(maxWidth:.infinity).padding(.vertical,48)
        }.background(LinearGradient(colors:[t.side,t.paper,t.side],startPoint:.topLeading,endPoint:.bottomTrailing))
    }
}
struct Idle:View {
    @ObservedObject var m:Messenger
    let t:Theme
    var body:some View {
        TimelineView(.periodic(from:.now,by:10)) { context in
            let date = context.date
            let night = !(7..<22).contains(Calendar.current.component(.hour,from:date))
            Button { m.open(m.unread.first ?? m.room) } label:{
                VStack(spacing:22) {
                    Bird().frame(width:74,height:74)
                    Text(date.formatted(.dateTime.weekday(.wide).month(.wide).day())).font(.title)
                    Text(date,style:.time).font(.system(size:146,weight:.bold,design:t.design)).monospacedDigit().minimumScaleFactor(0.45).lineLimit(1)
                    Text(!m.online ? "Reconnecting…" : m.unread.isEmpty ? "All caught up" : "New from "+m.unread.map{m.name($0)}.joined(separator:", ")).font(.title2)
                    Text("Tap to open Pidge").opacity(0.72)
                }.padding(20).frame(maxWidth:.infinity,maxHeight:.infinity)
                    .foregroundColor(night ? Color(rgb:0xb6a6cd) : t.ink)
                    .background(night ? Color(rgb:0x151222) : t.side).contentShape(Rectangle())
            }.buttonStyle(.plain)
        }
    }
}

struct Root:View {
    @StateObject var m = Messenger()
    @AppStorage("theme") var theme = Theme.glass.rawValue
    @AppStorage("homeMode") var wall = homeDefault
    @Environment(\.scenePhase) var phase
    var t:Theme { Theme(rawValue:theme) ?? .glass }
    var body:some View {
        Group {
            if m.feed == nil { Gate(m:m,t:t) }
            else if m.clock { Idle(m:m,t:t) }
            else {
                GeometryReader { g in
                    HStack(spacing:0) {
                        Sidebar(m:m,t:t).frame(width:max(214,min(310,g.size.width*0.28)))
                        Conversation(m:m,t:t)
                    }.frame(width:g.size.width,height:g.size.height)
                }
            }
        }.foregroundColor(t.ink).font(.system(size:17,design:t.design))
        .accentColor(t.accent).buttonStyle(Pill(theme:t)).preferredColorScheme(.light)
        .alert("Pidge",isPresented:Binding(get:{!m.error.isEmpty},set:{if !$0 {m.error = ""}})) {
            Button("OK") { m.error = "" }
        } message:{Text(m.error)}
        .simultaneousGesture(DragGesture(minimumDistance:0).onChanged { _ in if !m.clock { m.activity = Date() } })
        .task {
            while !Task.isCancelled {
                #if os(iOS)
                UIApplication.shared.isIdleTimerDisabled = phase == .active
                #endif
                if wall && !m.clock && m.draft.isEmpty && Date().timeIntervalSince(m.activity)>180 && m.feed != nil { m.clock = true }
                await m.sync()
                try? await Task.sleep(nanoseconds:2_500_000_000)
            }
        }
        #if os(iOS)
        .statusBar(hidden:true)
        .onChange(of:phase) { UIApplication.shared.isIdleTimerDisabled = $0 == .active }
        #endif
    }
}
@main struct PidgeApp:App {
    init() { UserDefaults.standard.register(defaults:["sounds":true]) }
    var body:some Scene {
        WindowGroup {
            #if os(macOS)
            Root().frame(minWidth:780,minHeight:540)
            #else
            Root()
            #endif
        }
        #if os(macOS)
        .commands { CommandGroup(replacing:.newItem) {} }
        #endif
    }
}
