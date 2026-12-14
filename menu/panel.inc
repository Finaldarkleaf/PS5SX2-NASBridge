// SPDX-License-Identifier: GPL-3.0-or-later
// Included by GSRenderer.cpp. Only the render thread owns the panel texture.
template<bool tracking> static void DrawNasBridgePanel()
{
    if(!g_gs_device) return;
    const unsigned key=tracking?nb::trackRevision.load():nb::revision.load();
    if(!key) return;
    constexpr int W=tracking?nb::trackW:nb::width,H=tracking?nb::trackH:nb::height;
    static GSTexture* tex=nullptr;
    static GSDevice* owner=nullptr;
    static unsigned last=-1;
    if (owner != g_gs_device.get()) { owner=g_gs_device.get(); tex=nullptr; }
    if (!tex) {
        tex=owner->CreateTexture(W,H,1,GSTexture::Format::Color);
        last=-1;
        if (!tex) {  return; }
    }
    if (key!=last) {
        std::shared_ptr<const nb::Pixels> px;
        { std::lock_guard guard(nb::lock); px=tracking?nb::trackSurface:nb::surface; }
        if(!px || !tex->Update(GSVector4i(0,0,W,H),px->data(),W*4)) return;
        last=key;
        if(!tracking) nb::painted=true;
    }
    float ww=owner->GetWindowWidth(),wh=owner->GetWindowHeight();
    float scale=std::min(ww/1920.f,wh/1080.f);
    float x=std::floor((ww-W*scale)/2),y=std::floor((wh-H*scale)/2);
    if(tracking) {
        static unsigned pulseKey=0,frame=0;
        int corner=nb::pinCorner.load();
        scale*=0.8f+0.2f*nb::pinScale.load();
        x=(corner&1)?32*scale:ww-(W+32)*scale;
        if(key==nb::flashRevision.load()) {
            if(key!=pulseKey) {pulseKey=key;frame=0;}
            if(frame<18) {
                float t=float(frame++)/18.f;
                x+=((corner&1)?1.f:-1.f)*72.f*t*(1.f-t)*scale;
            }
        }
        y=corner>=2?wh-(H+34)*scale:34*scale;
    }
    OrbisVkPresentBlend(tex,GSVector4(0,0,1,1),GSVector4(x,y,x+W*scale,y+H*scale));
}

static void DrawNasBridgeSettings() {
    if(nb::active) DrawNasBridgePanel<false>();
}

static void DrawNasBridgeTracker() {
    if(!nb::active && nb::trackRevision.load()) DrawNasBridgePanel<true>();
}
