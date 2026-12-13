if(hub::home().open) {
        auto& h=hub::home();
        auto& db=nblib::library();
        Fonts::AddRoundedRect(ui,0,0,W,H,0,Rgba(0,0,0,0.83f));
        Fonts::AddRoundedRect(ui,490*k,230*k,2860*k,1700*k,58*k,Rgba(0.065f,0.07f,0.13f));
        auto label=[&](float x,float y,float px,float width,const std::string& s,uint32_t color){
            m_fonts->AddText(ui,Fit(*m_fonts,s,px*k,width*k).c_str(),x*k,y*k,px*k,color,0.3f);
        };
        label(610,365,60,2200,h.page==2?"Dashboard":h.page?"Discover":"Library",white);
        label(2420,365,38,830,h.page==2?"L1  Discover    R1  Library":h.page?"L1  Library    R1  Dashboard":"L1  Dashboard    R1  Discover",accent);
        char total[64]={};
        std::snprintf(total,sizeof(total),"%.2f TB",double(h.bytes)/1e12);
        label(610,470,39,2550,std::to_string(h.count)+" games       "+(h.bytes>=1000000000000ULL?std::string(total):SizeText(h.bytes))+"       "+nblib::duration(h.seconds)+" played",dim);
        if(n) sprite(m_selected,610*k,615*k,670*k,952*k);
        std::string version="No game",member=h.current();
        if(n) {
            auto& item=m_games[m_selected];
            auto& v=h.versions[hub::fold(item.title)];
            version=std::to_string(v.size())+"    "+item.region+"    "+item.serial;
            if(h.data.count(h.key(member,db.id(item.path)))) member="Remove from   "+member;
            else if(!member.empty()) member="Add to   "+member;
            label(610,1660,40,680,item.title,white);
        }
        auto row=[&](int i,const std::string& title,const std::string& value){
            float y=635+i*122;
            bool active=h.row==i;
            if(active) Fonts::AddRoundedRect(ui,1370*k,(y-52)*k,1870*k,104*k,22*k,white);
            auto ink=Rgba(0.06f,0.06f,0.12f);
            label(1410,y,42,740,title,active?ink:white);
            label(2180,y,38,1000,value,active?ink:dim);
        };
        if(h.page==2) {
            label(1410,650,46,1750,std::to_string(h.favourites)+" favourites      "+std::to_string(h.playedCount)+" played      "+std::to_string(h.count-h.playedCount)+" unplayed",white);
            label(1410,800,40,1730,"MOST PLAYED",accent);
            if(h.leaders.empty()) label(1410,950,40,1730,"Play a game to start tracking time",dim);
            int rank=0;
            for(const auto& entry:h.leaders) {
                float y=935+rank*137;
                label(1410,y,44,1320,std::to_string(rank+1)+"    "+entry.second,white);
                label(2810,y,40,390,nblib::duration(entry.first),accent);
                ++rank;
            }
        } else if(h.page) {
            row(0,"Region",h.region.empty()?"All regions":h.region);
            row(1,"Language",h.language.empty()?"All languages":h.language);
            row(2,"Preferred region",h.preferred.empty()?"No preference":h.preferred);
            row(3,"Recently added",h.added?"On":"Off");
            row(4,"Random game","Select from this shelf");
            row(5,"Clear filters","Show all games");
            row(6,"Region for this title",n?(h.overrideFor(m_games[m_selected].title).empty()?"Use global setting":h.overrideFor(m_games[m_selected].title)):"No selection");
            label(1410,1500,42,1730,std::to_string(n)+" matches on shelf",accent);
            label(1410,1580,35,1730,"A preferred region enables title grouping.",dim);
            label(1410,1660,35,1730,"Languages come from tags and local metadata.",dim);
        } else {
        row(0,"Continue playing",n?"Newest slot or normal boot":"Select a game first");
        row(1,"Recently played","Newest first");
        row(2,"Sort by",hub::sorts[h.sort]);
        row(3,"Group matching titles",h.grouped?"On":"Off");
        row(4,"Versions",version);
        row(5,"New collection",n?"Include selected game":"Empty");
        row(6,"Membership",member);
        row(7,"Open collection",h.current());
        row(8,"All games","Clear filters");
        }
        label(610,1810,38,2570,h.page==2?"Cross   Open most played       Circle   Close":h.note.empty()?"Up / Down   Navigate      Left / Right   Change      Cross   Select      Circle   Close":h.note,accent);
    }
    if(gridui::info && n)