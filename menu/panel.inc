// SPDX-License-Identifier: GPL-3.0-or-later
// Included by GSRenderer.cpp. Only the render thread owns the panel texture.
static void DrawNasBridgeSettings()
{
    if(!nb::active || !g_gs_device) return;
    const unsigned key=nb::revision.load();
    if(!key) return;
    constexpr int W=1080,H=848;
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
        std::vector<u32> px(W*H,0xff22170fu);
        auto box=[&](int x,int y,int w,int h,u32 color) {
            for(int i=y;i<y+h;i++) std::fill_n(px.data()+i*W+x,w,color);
        };
        auto text=[&](int x,int y,const char* str,int scale,u32 color) {
            orbis_text_rgba(px.data(),W,H,x,y,str,scale,color);
        };
        constexpr u32 mint=0xffdbed72u, white=0xfffdfaf5u, grey=0xffd8bda4u;
        box(0,0,W,6,mint);
        nb::Frame f;
        { std::lock_guard guard(nb::lock); f=nb::frame; }
        auto line=[&](int x,int y,std::string s,int n,int scale,u32 color){
            if(int(s.size())>n) s=s.substr(0,n-3)+"...";
            for(char& c:s) {
                if(c>='a' && c<='z') c-=32;
                if((unsigned char)c>=128) c=' ';
            }
            text(x,y,s.c_str(),scale,color);
        };
        line(36,32,f.title,33,5,white);
        line(36,89,f.scope,54,3,mint);
        for(int i=0;i<9;i++) {
            int y=136+i*60;
            bool sel=i==f.selected;
            if(sel){box(20,y,1040,54,0xff624127u);box(20,y,6,54,mint);}
            line(42,y+16,f.label[i],32,3,sel?white:grey);
            line(652,y+16,f.value[i],22,3,sel?mint:white);
        }
        box(32,690,1016,2,0xff563e2cu);
        line(36,710,f.status,55,3,mint);
        line(36,756,f.hint,55,3,white);
        line(36,800,"L1 / R1  PAGES    UP / DOWN  SELECT    CIRCLE  RESUME",55,3,grey);
        tex->Update(GSVector4i(0,0,W,H),px.data(),W*4);
        last=key;
        nb::painted=true;
    }
    float ww=owner->GetWindowWidth(), wh=owner->GetWindowHeight();
    float k=std::min(ww/1920.0f,wh/1080.0f);
    float x=std::floor(ww-1130*k), y=std::floor((wh-H*k)*0.5f);
    owner->PresentRect(tex,GSVector4(0,0,1,1),nullptr,GSVector4(x,y,x+W*k,y+H*k),PresentShader::COPY,0.0f,Nearest);
}
