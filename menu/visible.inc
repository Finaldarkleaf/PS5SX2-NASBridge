    const int total=int(m_slots.size()+m_shelved.size());
    std::vector<int> wanted;
    if(total>0) {
        auto& prefs=nblib::library();
        wanted=prefs.grid?gridui::Page(prefs.density,m_selected).visible(m_index,m_selected):shelfcache::near(m_index,m_selected,int(m_scroll));
        shelfcache::request(wanted,total);
        auto retire=[&](Slot& slot,int index) {
            if(!slot.placeholder && !slot.cover && !slot.spine) return;
            if(std::find(wanted.begin(),wanted.end(),index)!=wanted.end()) return;
            m_renderer->FreeTextureSet(slot.set);
            m_renderer->DestroyTexture(slot.cover);
            m_renderer->DestroyTexture(slot.placeholder);
            m_renderer->DestroyTexture(slot.spine);
            slot=Slot();
        };
        for(size_t j=0;j<m_slots.size();j++) retire(m_slots[j],m_index[j]);
        for(auto& h:m_shelved) retire(h.slot,h.index);
    }
