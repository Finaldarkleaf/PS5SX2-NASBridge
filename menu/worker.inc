    if(n>100) {
        // The UI publishes original game IDs, including jumps across hidden titles.
        // Only the worker decodes images. Never block the UI on disk or network I/O.
        CoverFinder local(m_cfg.manual_dir,m_cfg.cache_dir);
        std::vector<bool> attempted(n,false);
        while(!m_stop) {
            unsigned stage=0;
            int i=-1;
            {
                std::lock_guard lock(m_mutex);
                if(m_results.size()<8) {
                    std::lock_guard plan(shelfcache::guard);
                    i=shelfcache::pick(stage);
                }
            }
            if(i<0) {usleep(5000);continue;}
            CoverImage front,spine;
            bool ready=true;
            unsigned next=stage+1;
            if(stage==0) {
                PaintSpine(*m_fonts,m_games[i],spine);
                PaintPlaceholder(*m_fonts,m_games[i],front);
                spine.game=i;
            } else {
                bool upgrade=false;
                if(stage==1) {
                    ready=FindLocalCover(local,i,front,upgrade);
                    if(!upgrade || attempted[i] || !MayDownload(i)) next=3;
                } else {
                    attempted[i]=true;
                    ready=DownloadCover(i,front);
                }
                front.kind=CoverImage::Cover;
            }
            front.game=i;
            std::lock_guard lock(m_mutex);
            std::lock_guard plan(shelfcache::guard);
            if(std::find(shelfcache::order.begin(),shelfcache::order.end(),i)==shelfcache::order.end()
                || shelfcache::stages[i]!=stage) continue;
            shelfcache::stages[i]=next;
            if(stage==0) m_results.push_back(std::move(spine));
            if(ready) m_results.push_back(std::move(front));
        }
        return;
    }
