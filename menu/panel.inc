// SPDX-License-Identifier: GPL-3.0-or-later
// Included by GSRenderer.cpp. Only the render thread owns the panel texture.
extern std::atomic<int> nb_row, nb_vibration, nb_strength, nb_filter_delta;
static void DrawNasBridgeSettings()
{
    const int row = nb_row.load();
    if (row < 0 || !g_gs_device) return;
    const int fps = std::clamp(g_orbis_overlay_mode.load(), -1, 2);
    const int graph = !!g_orbis_fps_graph.load();
    const int vibration = !!nb_vibration.load();
    const int strength = std::clamp(nb_strength.load(), 0, 999);
    const int key = (((((row*4 + s_orbis_mode)*4 + fps+1)*2 + graph)*2 + vibration)*1000 + strength);
    constexpr int W=720, H=516;
    static GSTexture* tex=nullptr;
    static GSDevice* owner=nullptr;
    static int last=-1;
    if (owner != g_gs_device.get()) { owner=g_gs_device.get(); tex=nullptr; }
    if (!tex) {
        tex=owner->CreateTexture(W,H,1,GSTexture::Format::Color);
        last=-1;
        if (!tex) { nb_row.store(-1); return; }
    }
    if (key!=last) {
        std::vector<u32> px(W*H,0xff22170fu);
        auto box=[&](int x,int y,int w,int h,u32 color) {
            for(int i=y;i<y+h;i++) std::fill_n(px.data()+i*W+x,w,color);
        };
        auto text=[&](int x,int y,const char* str,int scale,u32 color) {
            orbis_text_rgba(px.data(),W,H,x,y,str,scale,color);
        };
        constexpr u32 mint=0xffdbed72u, white=0xfffdfaf5u, grey=0xffd8bda4u;
        box(0,0,W,6,mint);
        text(32,31,"QUICK SETTINGS",5,white);
        text(32,86,"CURRENT GAME / LIVE",3,mint);
        const char* modes[]={"DEFAULT","OFF","FPS","FPS / LOAD"};
        char level[12];
        snprintf(level,sizeof(level),"%d%%",strength);
        const char* labels[]={"FILTER","PERFORMANCE","FPS GRAPH","VIBRATION","STRENGTH","BACK TO SHELF"};
        const char* values[]={s_orbis_modes[s_orbis_mode].name,modes[fps+1],
            graph?"ON":"OFF", vibration?"ON":"OFF",level,"CROSS"};
        for(int i=0;i<6;i++) {
            int y=122+i*54;
            if (row==i) { box(19,y,682,50,0xff624127u); box(19,y,6,50,mint); }
            text(39,y+11,labels[i],4,row==i?white:grey);
            text(430,y+11,values[i],4,row==i?mint:white);
        }
        box(29,456,662,2,0xff563e2cu);
        text(32,475,"LEFT / RIGHT  CHANGE    CIRCLE  CLOSE",3,grey);
        tex->Update(GSVector4i(0,0,W,H),px.data(),W*4);
        last=key;
    }
    float ww=owner->GetWindowWidth(), wh=owner->GetWindowHeight();
    float k=std::min(ww/1920.0f,wh/1080.0f);
    float x=std::floor(ww-768*k), y=std::floor((wh-H*k)*0.5f);
    owner->PresentRect(tex,GSVector4(0,0,1,1),nullptr,GSVector4(x,y,x+W*k,y+H*k),PresentShader::COPY,0.0f,Nearest);
}
