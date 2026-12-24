# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
base=Path("upstream/ps5/frontend")
for name in ("fe_covers.cpp","fe_app.cpp"):
    path=base/name
    src='#include "window.h"\n'+path.read_text()
    if name=="fe_covers.cpp":
        (base/"window.h").write_bytes(Path("menu/window.h").read_bytes())
        marker="// Spines and placeholders first:"
        assert src.count(marker)==1
        src=src.replace(marker,Path("menu/worker.inc").read_text()+marker)
    else:
        start=src.index("// The author's handles")
        src=src[:start]+src[src.index("uint32_t Rgba",start):]
        start=src.index("// Wordmark (")
        end=src.index("if (!clock.empty())",start)
        src=src[:start]+'''float x = margin;
    x += m_fonts->AddText(ui, "PS5SX2", x, 150.0f * k, 60.0f * k, white, 0.8f);
    m_fonts->AddText(ui, "-NASBridge", x, 150.0f * k, 60.0f * k, accent, 0.8f);
    '''+src[end:]
        src=src.replace('margin, 290.0f * k, 34.0f * k, dim','margin, 214.0f * k, 34.0f * k, dim')
        src=src.replace('350.0f : 290.0f','274.0f : 214.0f')
        src=src.replace("void App::Shutdown()",'''static Texture* waitingFront=nullptr;
static Texture* waitingSpine=nullptr;
static VkDescriptorSet waitingSet=VK_NULL_HANDLE;
void App::Shutdown()''')
        src=src.replace("m_renderer->SetAtlas(nullptr);",'''m_renderer->FreeTextureSet(waitingSet);
    m_renderer->DestroyTexture(waitingFront);
    m_renderer->DestroyTexture(waitingSpine);
    waitingSet=VK_NULL_HANDLE;
    waitingFront=waitingSpine=nullptr;
    m_renderer->SetAtlas(nullptr);''')
        marker="int budget = 4; // textures a frame"
        assert src.count(marker)==1
        src=src.replace(marker,Path("menu/visible.inc").read_text()+'''
    if(!waitingSet && !m_slots.empty()) {
        GameInfo pending;
        pending.title="Loading...";
        auto create=[&](CoverImage& image) {
            return m_renderer->CreateTexture(image.width,image.height,VK_FORMAT_R8G8B8A8_UNORM,image.rgba.data());
        };
        CoverImage temp;
        if(!waitingFront) {CoverService::PaintPlaceholder(*m_fonts,pending,temp);waitingFront=create(temp);}
        if(!waitingSpine) {CoverService::PaintSpine(*m_fonts,pending,temp);waitingSpine=create(temp);}
        if(waitingFront && waitingSpine) waitingSet=m_renderer->AllocTextureSet(waitingFront,waitingFront,waitingSpine);
    }
    int budget=4;''')
        src=src.replace("// vk-285-137: img.game",'''if(total>0 && std::find(wanted.begin(),wanted.end(),img.game)==wanted.end()) continue;
        // vk-285-137: img.game''')
        src=src.replace("if (!s.set)\n\t\t\tcontinue;","if (!s.set && !waitingSet) continue;").replace("b.set = s.set;","b.set = s.set ? s.set : waitingSet;")
        failure="if (!t)\n\t\t\tcontinue;"
        assert src.count(failure)==1
        src=src.replace(failure,"if (!t) { shelfcache::retryUpload(img.game); continue; }")
        # The shared spine is owned by the app, never by an individual slot.
        condition="s.dirty && s.spine && s.placeholder"
        args="s.cover ? s.cover : s.placeholder, s.placeholder, s.spine"
        assert src.count(condition)==1 and src.count(args)==1
        src=src.replace(condition,"s.dirty && (s.spine || waitingSpine) && (s.cover || s.placeholder)")
        src=src.replace(args,"s.cover ? s.cover : s.placeholder, s.placeholder ? s.placeholder : s.cover, s.spine ? s.spine : waitingSpine")
        src=src.replace("s.dirty = false;","s.dirty = !s.set;")
        assert "kDiscordHandle" not in src and "s.set ? s.set : waitingSet" in src
    path.write_text(src)
