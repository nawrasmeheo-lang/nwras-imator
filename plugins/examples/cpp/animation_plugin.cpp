#include "../../native/include/nwras_plugin.h"
#include <cmath>

namespace {
const NwrasHostApiV1* gHost = nullptr;
uint32_t gEntity = 0;
int32_t gStartFrame = 1, gEndFrame = 60;
NwrasTransformV1 gStart{}, gEnd{};
bool gHasStart = false, gHasEnd = false;

bool Selected(uint32_t& id) {
    return gHost && gHost->get_selected_entity &&
        gHost->get_selected_entity(gHost->host_context, &id) != 0;
}
bool Capture(NwrasTransformV1& out) {
    uint32_t id = 0;
    if (!Selected(id) || !gHost->get_local_transform ||
        !gHost->get_local_transform(gHost->host_context, id, &out)) return false;
    gEntity = id;
    return true;
}
float Lerp(float a, float b, float t) { return a + (b - a) * t; }
void NormalizeQuaternion(float q[4]) {
    const float length = std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    if (length < 1.0e-6f) { q[0]=q[1]=q[2]=0.0f; q[3]=1.0f; return; }
    for (int i=0;i<4;++i) q[i] /= length;
}
void DrawPanel(const NwrasUiApiV1* ui, void*) {
    if (!ui || !gHost) return;
    ui->text("NWRAS ANIMATION - basic transform keyframes");
    ui->text("Select an object in the Outliner before capturing keys.");
    uint32_t selected = 0;
    if (Selected(selected)) ui->text("A scene object is selected.");
    else ui->text("No scene object selected.");
    if (ui->button("Capture Start Key")) {
        NwrasTimelineStateV1 timeline{};
        if (Capture(gStart)) {
            gHasStart = true;
            gHasEnd = false;
            if (gHost->get_timeline_state && gHost->get_timeline_state(gHost->host_context, &timeline))
                gStartFrame = timeline.current_frame;
        }
    }
    if (ui->button("Capture End Key")) {
        NwrasTimelineStateV1 timeline{};
        uint32_t id = 0;
        if (gHasStart && Selected(id) && id == gEntity && gHost->get_local_transform &&
            gHost->get_local_transform(gHost->host_context, id, &gEnd) &&
            gHost->get_timeline_state && gHost->get_timeline_state(gHost->host_context, &timeline) &&
            timeline.current_frame > gStartFrame) {
            gEndFrame = timeline.current_frame;
            gHasEnd = true;
        }
    }
    ui->text(gHasStart ? "Start key: captured" : "Start key: empty");
    ui->text(gHasEnd ? "End key: captured" : "End key: empty");
    if (ui->button("Apply At Current Frame") && gHasStart && gHasEnd &&
        gHost->set_local_transform && gEntity != 0) {
        NwrasTimelineStateV1 timeline{};
        if (gHost->get_timeline_state && gHost->get_timeline_state(gHost->host_context, &timeline)) {
            const int span = gEndFrame - gStartFrame;
            const float t = span == 0 ? 0.0f :
                (timeline.current_frame <= gStartFrame ? 0.0f :
                 timeline.current_frame >= gEndFrame ? 1.0f :
                 float(timeline.current_frame-gStartFrame)/float(span));
            NwrasTransformV1 value = gStart;
            for (int i=0;i<3;++i) {
                value.position[i]=Lerp(gStart.position[i],gEnd.position[i],t);
                value.scale[i]=Lerp(gStart.scale[i],gEnd.scale[i],t);
            }
            float endQ[4];
            for(int i=0;i<4;++i) endQ[i]=gEnd.rotation_xyzw[i];
            float dot=0.0f;
            for(int i=0;i<4;++i) dot+=gStart.rotation_xyzw[i]*endQ[i];
            if(dot<0.0f) for(float& q : endQ) q=-q;
            for(int i=0;i<4;++i) value.rotation_xyzw[i]=Lerp(gStart.rotation_xyzw[i],endQ[i],t);
            NormalizeQuaternion(value.rotation_xyzw);
            gHost->set_local_transform(gHost->host_context,gEntity,&value);
        }
    }
    if (ui->button("Go To Start Frame") && gHost->set_current_frame)
        gHost->set_current_frame(gHost->host_context,gStartFrame);
    if (ui->button("Go To End Frame") && gHost->set_current_frame)
        gHost->set_current_frame(gHost->host_context,gEndFrame);
}
}

extern "C" NWRAS_PLUGIN_EXPORT int32_t nwras_plugin_init(
    const NwrasHostApiV1* host, NwrasPluginInfoV1* info) {
    if (!host || !info || host->abi_version != NWRAS_PLUGIN_ABI_VERSION ||
        host->struct_size < sizeof(NwrasHostApiV1)) return 1;
    if (!host->get_selected_entity || !host->get_local_transform ||
        !host->set_local_transform || !host->get_timeline_state || !host->set_current_frame) return 2;
    gHost=host;
    info->abi_version=NWRAS_PLUGIN_ABI_VERSION;
    info->struct_size=sizeof(NwrasPluginInfoV1);
    info->id="org.nwras.animation";
    info->name="NWras Animation";
    info->version="0.1.0";
    info->author="NWras-Imator";
    NwrasPanelV1 panel{sizeof(NwrasPanelV1),"animation.basic","Animation",DrawPanel,nullptr};
    if (!host->register_panel || host->register_panel(host->host_context,&panel)!=0) return 3;
    if (host->log_info) host->log_info(host->host_context,"NWras Animation extension loaded.");
    return 0;
}
extern "C" NWRAS_PLUGIN_EXPORT void nwras_plugin_shutdown(void) {
    gHost=nullptr; gEntity=0; gHasStart=false; gHasEnd=false;
}
