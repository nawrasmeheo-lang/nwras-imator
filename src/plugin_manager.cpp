#include "plugin_manager.h"
#include "imgui.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <system_error>
#ifdef _WIN32
# define NOMINMAX
# include <windows.h>
#else
# include <dlfcn.h>
#endif
namespace fs = std::filesystem;
namespace {
std::string JsonString(const std::string& json, const char* key) {
    const std::regex re(std::string("\\\"") + key + "\\\"\\s*:\\s*\\\"([^\\\"]*)\\\"");
    std::smatch match;
    return std::regex_search(json, match, re) ? match[1].str() : std::string();
}
std::vector<std::string> JsonStringArray(const std::string& json, const char* key) {
    const std::regex field(std::string("\\\"") + key + "\\\"\\s*:\\s*\\[([^\\]]*)\\]");
    std::smatch match;
    std::vector<std::string> values;
    if (!std::regex_search(json, match, field)) return values;
    const std::string body = match[1].str();
    const std::regex item("\\\"([^\\\"]*)\\\"");
    for (std::sregex_iterator it(body.begin(), body.end(), item), end; it != end; ++it)
        values.push_back((*it)[1].str());
    return values;
}
bool IsInside(const fs::path& child, const fs::path& parent) {
    auto c=child.begin(), p=parent.begin();
    for (; p!=parent.end(); ++p,++c) if(c==child.end() || *c!=*p) return false;
    return true;
}
void* OpenLibrary(const fs::path& path) {
#ifdef _WIN32
    return reinterpret_cast<void*>(LoadLibraryW(path.wstring().c_str()));
#else
    return dlopen(path.c_str(), RTLD_NOW|RTLD_LOCAL);
#endif
}
void* FindSymbol(void* handle,const char* name) {
#ifdef _WIN32
    return reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(handle),name));
#else
    return dlsym(handle,name);
#endif
}
void CloseLibrary(void* handle) {
    if(!handle)return;
#ifdef _WIN32
    FreeLibrary(reinterpret_cast<HMODULE>(handle));
#else
    dlclose(handle);
#endif
}
std::string PlatformError() {
#ifdef _WIN32
    return "Windows loader error "+std::to_string(GetLastError());
#else
    const char* e=dlerror(); return e?e:"unknown dynamic loader error";
#endif
}
}
NwrasPluginManager::NwrasPluginManager() {
    hostApi_.abi_version=NWRAS_PLUGIN_ABI_VERSION;
    hostApi_.struct_size=sizeof(hostApi_);
    hostApi_.host_context=this;
    hostApi_.log_info=&LogInfo; hostApi_.log_error=&LogError;
    hostApi_.register_panel=&RegisterPanel; hostApi_.register_command=&RegisterCommand;
    hostApi_.register_menu_item=&RegisterMenuItem;
    hostApi_.get_selected_entity=&GetSelectedEntity;
    hostApi_.get_local_transform=&GetLocalTransform;
    hostApi_.set_local_transform=&SetLocalTransform;
    hostApi_.get_timeline_state=&GetTimelineState;
    hostApi_.set_current_frame=&SetCurrentFrame;
    uiApi_.abi_version=NWRAS_PLUGIN_ABI_VERSION; uiApi_.struct_size=sizeof(uiApi_);
    uiApi_.text=&UiText; uiApi_.button=&UiButton; uiApi_.separator=&UiSeparator;
    uiApi_.checkbox=&UiCheckbox; uiApi_.input_int=&UiInputInt;
    uiApi_.slider_float=&UiSliderFloat; uiApi_.same_line=&UiSameLine;
}
NwrasPluginManager::~NwrasPluginManager(){ for(std::size_t i=0;i<libraries_.size();++i)Unload(i); }

void NwrasPluginManager::SetRuntimeContext(NwrasScene* scene, NwrasEntityId* selectedEntity, int* currentFrame, bool* playing, int* startFrame, int* endFrame) {
    scene_=scene; selectedEntity_=selectedEntity; currentFrame_=currentFrame; playing_=playing; startFrame_=startFrame; endFrame_=endFrame;
}
int32_t NwrasPluginManager::GetSelectedEntity(void* ctx, uint32_t* out) {
    auto* self=static_cast<NwrasPluginManager*>(ctx);
    if(!self||!self->selectedEntity_||!out||*self->selectedEntity_==NWrasInvalidEntity)return 0;
    *out=*self->selectedEntity_; return 1;
}
int32_t NwrasPluginManager::GetLocalTransform(void* ctx,uint32_t id,NwrasTransformV1* out) {
    auto* self=static_cast<NwrasPluginManager*>(ctx);
    if(!self||!self->scene_||!out)return 0;
    const auto* node=self->scene_->Graph().Find(id); if(!node)return 0;
    out->position[0]=node->local.position.x; out->position[1]=node->local.position.y; out->position[2]=node->local.position.z;
    out->rotation_xyzw[0]=node->local.rotation.x; out->rotation_xyzw[1]=node->local.rotation.y; out->rotation_xyzw[2]=node->local.rotation.z; out->rotation_xyzw[3]=node->local.rotation.w;
    out->scale[0]=node->local.scale.x; out->scale[1]=node->local.scale.y; out->scale[2]=node->local.scale.z; return 1;
}
int32_t NwrasPluginManager::SetLocalTransform(void* ctx,uint32_t id,const NwrasTransformV1* in) {
    auto* self=static_cast<NwrasPluginManager*>(ctx); if(!self||!self->scene_||!in)return 0;
    NwrasCoreTransform t;
    t.position={in->position[0],in->position[1],in->position[2]};
    t.rotation={in->rotation_xyzw[0],in->rotation_xyzw[1],in->rotation_xyzw[2],in->rotation_xyzw[3]};
    t.scale={in->scale[0],in->scale[1],in->scale[2]};
    return self->scene_->SetEntityTransform(id,t)?1:0;
}
int32_t NwrasPluginManager::GetTimelineState(void* ctx,NwrasTimelineStateV1* out) {
    auto* self=static_cast<NwrasPluginManager*>(ctx);
    if(!self||!out||!self->currentFrame_||!self->startFrame_||!self->endFrame_||!self->playing_)return 0;
    out->current_frame=*self->currentFrame_; out->start_frame=*self->startFrame_; out->end_frame=*self->endFrame_; out->is_playing=*self->playing_?1:0; return 1;
}
int32_t NwrasPluginManager::SetCurrentFrame(void* ctx,int32_t frame) {
    auto* self=static_cast<NwrasPluginManager*>(ctx);
    if(!self||!self->currentFrame_||!self->startFrame_||!self->endFrame_)return 0;
    *self->currentFrame_=std::max(*self->startFrame_,std::min(*self->endFrame_,frame)); return 1;
}

void NwrasPluginManager::LogInfo(void*,const char* m){std::cout<<"[Nwras plugin] "<<(m?m:"")<<std::endl;}
void NwrasPluginManager::LogError(void*,const char* m){std::cerr<<"[Nwras plugin error] "<<(m?m:"")<<std::endl;}
void NwrasPluginManager::UiText(const char* value){ImGui::TextUnformatted(value?value:"");}
int32_t NwrasPluginManager::UiButton(const char* label){return ImGui::Button(label?label:"")?1:0;}
void NwrasPluginManager::UiSeparator(){ImGui::Separator();}
int32_t NwrasPluginManager::UiCheckbox(const char* label,int32_t* value){
    if(!value)return 0; bool v=*value!=0; const bool changed=ImGui::Checkbox(label?label:"",&v); *value=v?1:0; return changed?1:0;
}
int32_t NwrasPluginManager::UiInputInt(const char* label,int32_t* value){
    if(!value)return 0; int v=*value; const bool changed=ImGui::InputInt(label?label:"",&v); *value=v; return changed?1:0;
}
int32_t NwrasPluginManager::UiSliderFloat(const char* label,float* value,float minValue,float maxValue){
    if(!value||minValue>maxValue)return 0; return ImGui::SliderFloat(label?label:"",value,minValue,maxValue)?1:0;
}
void NwrasPluginManager::UiSameLine(){ImGui::SameLine();}
int32_t NwrasPluginManager::RegisterPanel(void* ctx,const NwrasPanelV1* p){
    auto* self=static_cast<NwrasPluginManager*>(ctx);
    if(!self||self->initializingPluginId_.empty()||!p||p->struct_size<sizeof(NwrasPanelV1)||!p->id||!p->title||!p->draw)return 1;
    for(const auto& x:self->panels_)if(x.owner==self->initializingPluginId_&&x.id==p->id)return 2;
    self->panels_.push_back({self->initializingPluginId_,p->id,p->title,p->draw,p->user_data,true}); return 0;
}
int32_t NwrasPluginManager::RegisterCommand(void* ctx,const NwrasCommandV1* c){
    auto* self=static_cast<NwrasPluginManager*>(ctx);
    if(!self||self->initializingPluginId_.empty()||!c||c->struct_size<sizeof(NwrasCommandV1)||!c->id||!c->label||!c->execute)return 1;
    for(const auto& x:self->commands_)if(x.owner==self->initializingPluginId_&&x.id==c->id)return 2;
    self->commands_.push_back({self->initializingPluginId_,c->id,c->label,c->execute,c->user_data}); return 0;
}
int32_t NwrasPluginManager::RegisterMenuItem(void* ctx,const NwrasMenuItemV1* item){
    auto* self=static_cast<NwrasPluginManager*>(ctx);
    if(!self||self->initializingPluginId_.empty()||!item||item->struct_size<sizeof(NwrasMenuItemV1)||
       !item->menu||!item->id||!item->label||!item->execute)return 1;
    for(const auto& x:self->menuItems_)if(x.owner==self->initializingPluginId_&&x.id==item->id)return 2;
    self->menuItems_.push_back({self->initializingPluginId_,item->menu,item->id,item->label,
        item->shortcut?item->shortcut:"",item->execute,item->user_data}); return 0;
}
bool NwrasPluginManager::InstallFromFolder(const std::string& sourceFolder) {
    lastError_.clear();
    std::error_code ec;
    const fs::path source = fs::weakly_canonical(fs::path(sourceFolder), ec);
    if (ec || !fs::is_directory(source, ec)) { lastError_ = "Selected package folder does not exist."; return false; }
    const fs::path manifest = source / "manifest.json";
    if (!fs::is_regular_file(manifest, ec)) { lastError_ = "Package is missing manifest.json."; return false; }
    std::ifstream in(manifest);
    const std::string json((std::istreambuf_iterator<char>(in)), {});
    const std::string id = JsonString(json, "id");
    const std::string name = JsonString(json, "name");
    const std::string version = JsonString(json, "version");
    const std::string entry = JsonString(json, "entry");
    if (id.empty() || name.empty() || version.empty() || entry.empty() ||
        id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-") != std::string::npos ||
        id.find('/') != std::string::npos || id.find('\\') != std::string::npos) {
        lastError_ = "Package manifest has invalid or unsafe identity fields."; return false;
    }
    fs::path root;
#ifdef _WIN32
    if (const char* home = std::getenv("USERPROFILE")) root = fs::path(home) / ".nwras-imator" / "plugins";
#else
    if (const char* home = std::getenv("HOME")) root = fs::path(home) / ".nwras-imator" / "plugins";
#endif
    if (root.empty()) { lastError_ = "Could not determine the user plugin directory."; return false; }
    fs::create_directories(root, ec);
    if (ec) { lastError_ = "Could not create the user plugin directory: " + ec.message(); return false; }
    const fs::path destination = root / id;
    if (fs::exists(destination, ec)) { lastError_ = "An extension with this ID is already installed. Remove it before replacing."; return false; }
    fs::copy(source, destination, fs::copy_options::recursive, ec);
    if (ec) { lastError_ = "Package copy failed: " + ec.message(); return false; }
    Scan();
    return true;
}


bool NwrasPluginManager::Uninstall(std::size_t index) {
    lastError_.clear();
    if (index >= plugins_.size()) { lastError_ = "Invalid extension selection."; return false; }
    if (plugins_[index].loaded) Unload(index);

    std::error_code ec;
    fs::path root;
#ifdef _WIN32
    if (const char* home = std::getenv("USERPROFILE")) root = fs::path(home) / ".nwras-imator" / "plugins";
#else
    if (const char* home = std::getenv("HOME")) root = fs::path(home) / ".nwras-imator" / "plugins";
#endif
    if (root.empty()) { lastError_ = "Could not determine the user extension directory."; return false; }
    root = fs::weakly_canonical(root, ec);
    if (ec) { lastError_ = "Could not resolve the user extension directory."; return false; }
    const fs::path target = fs::weakly_canonical(fs::path(plugins_[index].folder), ec);
    if (ec || !IsInside(target, root) || target == root) {
        lastError_ = "Only extensions installed in the user extension directory can be uninstalled here.";
        return false;
    }
    fs::remove_all(target, ec);
    if (ec) { lastError_ = "Could not remove extension: " + ec.message(); return false; }
    Scan();
    return true;
}

void NwrasPluginManager::Scan(){
    for(std::size_t i=0;i<libraries_.size();++i)Unload(i);
    plugins_.clear();libraries_.clear();panels_.clear();commands_.clear();menuItems_.clear();lastError_.clear();
    std::vector<fs::path> roots{fs::current_path()/"plugins"};
    if(const char* home=std::getenv("HOME"))roots.emplace_back(fs::path(home)/".nwras-imator"/"plugins");
#ifdef _WIN32
    if(const char* home=std::getenv("USERPROFILE"))roots.emplace_back(fs::path(home)/".nwras-imator"/"plugins");
#endif
    std::vector<fs::path> canonicalRoots;
    for(const auto& root:roots){std::error_code ec;auto canonical=fs::weakly_canonical(root,ec);if(!ec)canonicalRoots.push_back(canonical);}
    for(const auto& root:canonicalRoots){
        std::error_code ec;if(!fs::is_directory(root,ec))continue;
        for(fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;it!=end&&!ec;it.increment(ec)){
            if(!it->is_regular_file(ec)||it->path().filename()!="manifest.json")continue;
            auto folder=fs::weakly_canonical(it->path().parent_path(),ec);if(ec){ec.clear();continue;}
            std::ifstream in(it->path());if(!in)continue;
            std::string json((std::istreambuf_iterator<char>(in)),{});
            NwrasPluginRecord p;p.folder=folder.string();
            p.id=JsonString(json,"id");p.name=JsonString(json,"name");p.version=JsonString(json,"version");
            p.author=JsonString(json,"author");p.language=JsonString(json,"language");p.entry=JsonString(json,"entry");
            p.description=JsonString(json,"description");p.permissions=JsonStringArray(json,"permissions");p.platforms=JsonStringArray(json,"platforms");
            if(p.id.empty()||p.name.empty()||p.version.empty()||p.entry.empty())p.status="Invalid manifest";
            else if(p.language=="python")p.status="Python runtime not integrated";
            else if(p.language!="cpp"&&p.language!="rust")p.status="Unsupported language";
            else p.status="Ready to load";
            plugins_.push_back(std::move(p));
        }
    }
    std::sort(plugins_.begin(),plugins_.end(),[](const auto&a,const auto&b){return a.id<b.id;});
    for(std::size_t i=1;i<plugins_.size();++i)if(!plugins_[i].id.empty()&&plugins_[i-1].id==plugins_[i].id){
        plugins_[i].status="Duplicate extension ID";plugins_[i-1].status="Duplicate extension ID";
    }
    libraries_.resize(plugins_.size());
}
bool NwrasPluginManager::Load(std::size_t index){
    if(index>=plugins_.size())return false;auto& p=plugins_[index];if(p.loaded)return true;lastError_.clear();
    if(p.status=="Duplicate extension ID"){lastError_="Duplicate extension IDs are not allowed.";return false;}
    if(p.language!="cpp"&&p.language!="rust"){lastError_="Only native C++/Rust plugins can be loaded.";return false;}
    std::error_code ec;const fs::path base=fs::weakly_canonical(p.folder,ec);
    fs::path candidate=base/fs::path(p.entry);
    if(!fs::exists(candidate,ec)){
#ifdef _WIN32
        candidate=base/(p.entry+".dll");
#elif __APPLE__
        candidate=base/("lib"+p.entry+".dylib");
#else
        candidate=base/("lib"+p.entry+".so");
#endif
    }
    const fs::path binary=fs::weakly_canonical(candidate,ec);
    if(ec||!IsInside(binary,base)||!fs::is_regular_file(binary,ec)){lastError_="Plugin entry is missing or escapes its folder.";p.status=lastError_;return false;}
    void* handle=OpenLibrary(binary);if(!handle){lastError_=PlatformError();p.status=lastError_;return false;}
    auto init=reinterpret_cast<NwrasPluginInitV1>(FindSymbol(handle,NWRAS_PLUGIN_ENTRY_SYMBOL));
    auto shutdown=reinterpret_cast<NwrasPluginShutdownV1>(FindSymbol(handle,"nwras_plugin_shutdown"));
    if(!init){lastError_="Required symbol nwras_plugin_init was not found.";CloseLibrary(handle);p.status=lastError_;return false;}
    NwrasPluginInfoV1 info{};info.abi_version=NWRAS_PLUGIN_ABI_VERSION;info.struct_size=sizeof(info);
    initializingPluginId_=p.id;int32_t rc=-1;
    try{rc=init(&hostApi_,&info);}catch(...){lastError_="An exception escaped the extension initializer.";rc=-1;}
    initializingPluginId_.clear();
    if(rc!=0||info.abi_version!=NWRAS_PLUGIN_ABI_VERSION||info.struct_size<sizeof(NwrasPluginInfoV1)||!info.id||p.id!=info.id){
        if(lastError_.empty())lastError_="Plugin initialization failed or ABI/manifest identity mismatch.";
        panels_.erase(std::remove_if(panels_.begin(),panels_.end(),[&](const auto&x){return x.owner==p.id;}),panels_.end());
        commands_.erase(std::remove_if(commands_.begin(),commands_.end(),[&](const auto&x){return x.owner==p.id;}),commands_.end());
        menuItems_.erase(std::remove_if(menuItems_.begin(),menuItems_.end(),[&](const auto&x){return x.owner==p.id;}),menuItems_.end());
        if(shutdown){try{shutdown();}catch(...){}}CloseLibrary(handle);p.status=lastError_;return false;
    }
    libraries_[index]={handle,shutdown};p.loaded=true;p.status="Loaded";lastError_.clear();return true;
}
void NwrasPluginManager::Unload(std::size_t index){
    if(index>=libraries_.size()||!libraries_[index].handle)return;
    const std::string owner=index<plugins_.size()?plugins_[index].id:std::string();
    panels_.erase(std::remove_if(panels_.begin(),panels_.end(),[&](const auto&x){return x.owner==owner;}),panels_.end());
    commands_.erase(std::remove_if(commands_.begin(),commands_.end(),[&](const auto&x){return x.owner==owner;}),commands_.end());
    menuItems_.erase(std::remove_if(menuItems_.begin(),menuItems_.end(),[&](const auto&x){return x.owner==owner;}),menuItems_.end());
    if(libraries_[index].shutdown){try{libraries_[index].shutdown();}catch(...){lastError_="Exception in extension shutdown callback.";}}
    CloseLibrary(libraries_[index].handle);libraries_[index]={};
    if(index<plugins_.size()){plugins_[index].loaded=false;plugins_[index].status="Disabled";}
}
void NwrasPluginManager::DrawRegisteredUI(){
    for(auto& p:panels_){if(!p.open)continue;const std::string windowTitle=p.title+"###nwras_panel_"+p.owner+"_"+p.id;
        if(ImGui::Begin(windowTitle.c_str(),&p.open)){try{p.draw(&uiApi_,p.userData);}catch(...){ImGui::TextColored(ImVec4(1,0.3f,0.3f,1),"Extension UI callback failed.");p.open=false;}}
        ImGui::End();
    }
    if(!commands_.empty()){
        if(ImGui::Begin("Extension Commands")){for(auto& c:commands_){ImGui::PushID((c.owner+c.id).c_str());if(ImGui::Button(c.label.c_str())){try{c.execute(c.userData);}catch(...){lastError_="Extension command callback threw an exception.";}}ImGui::PopID();}}
        ImGui::End();
    }
}

void NwrasPluginManager::DrawMenus(){
    for(std::size_t i=0;i<menuItems_.size();++i){
        const auto& first=menuItems_[i];
        bool alreadyDrawn=false;
        for(std::size_t j=0;j<i;++j)if(menuItems_[j].menu==first.menu){alreadyDrawn=true;break;}
        if(alreadyDrawn||!ImGui::BeginMenu(first.menu.c_str()))continue;
        for(auto& item:menuItems_)if(item.menu==first.menu){
            const char* shortcut=item.shortcut.empty()?nullptr:item.shortcut.c_str();
            if(ImGui::MenuItem(item.label.c_str(),shortcut)){
                try{item.execute(item.userData);}catch(...){lastError_="Extension menu callback threw an exception.";}
            }
        }
        ImGui::EndMenu();
    }
}
