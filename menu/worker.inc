    if(n>0) {
        // The UI publishes original game IDs, including jumps across hidden titles.
        // Only the worker decodes images. Never block the UI on disk or network I/O.
        CoverFinder local(m_cfg.manual_dir,m_cfg.cache_dir);
        shelfcache::Downloads downloads(n);
        std::vector<bool> found(n,false),needsDownload(n,false);
        while(!m_stop) {
            unsigned stage=0;
            int i=-1;
            bool manual=false;
            {
                std::lock_guard lock(m_mutex);
                std::lock_guard plan(shelfcache::guard);
                const auto& wanted=shelfcache::order;
                m_results.erase(std::remove_if(m_results.begin(),m_results.end(),[&](const CoverImage& img){
                    return std::find(wanted.begin(),wanted.end(),img.game)==wanted.end();
                }),m_results.end());
                // Keep the selected game's spine, placeholder and cover together, in order.
                if(!wanted.empty() && !m_results.empty() && m_results.front().game!=wanted.front())
                    std::stable_partition(m_results.begin(),m_results.end(),[&](const CoverImage& img){
                        return img.game==wanted.front();
                    });
                if(m_results.size()<8) {
                    i=shelfcache::pick(stage,&downloads);
                    if(shelfcache::refresh>=0 && shelfcache::refresh<n &&
                        shelfcache::stages[shelfcache::refresh]>=2) {
                        i=shelfcache::refresh;
                        stage=shelfcache::stages[i];
                        manual=true;
                    } else if(shelfcache::refresh>=0 &&
                        std::find(shelfcache::order.begin(),shelfcache::order.end(),shelfcache::refresh)==shelfcache::order.end())
                        shelfcache::refresh=-1;
                }
            }
            if(i<0) {usleep(5000);continue;}
            CoverImage front,spine;
            bool ready=true;
            unsigned next=stage+1;
            std::string result;
            if(manual) {
                CoverFinder fresh(m_cfg.manual_dir,m_cfg.cache_dir);
                bool upgrade=false;
                ready=FindLocalCover(fresh,i,front,upgrade);
                if(ready && !std::strcmp(front.source,"manual")) result="Custom artwork loaded";
                else if(m_games[i].serial.empty()) result="No serial for online lookup";
                else if(!m_cfg.allow_download || !m_download || m_cfg.url_template.empty()) result="Downloads disabled";
                else {
                    m_offline=false;
                    CoverImage image;
                    if(DownloadCover(i,image)) {
                        front=std::move(image);ready=true;result="Cover updated";
                    } else result="Download failed. Existing artwork kept";
                }
                next=3;
                front.kind=CoverImage::Cover;
            } else if(stage==0) {
                // One upload makes a local cover usable, even before its spine is painted.
                bool upgrade=false;
                ready=FindLocalCover(local,i,front,upgrade);
                found[i]=ready;
                needsDownload[i]=upgrade;
                front.kind=CoverImage::Cover;
            } else if(stage==1) {
                PaintSpine(*m_fonts,m_games[i],spine);
                spine.game=i;
                ready=!found[i];
                if(ready) PaintPlaceholder(*m_fonts,m_games[i],front);
                if(!needsDownload[i] || downloads.failures[i]>=2 || !MayDownload(i)) next=3;
            } else {
                // pick() enforces the shared offline cooldown and per-game limit.
                m_offline=false;
                ready=DownloadCover(i,front);
                if(!ready) {
                    downloads.failed(i,m_offline,shelfcache::Clock::now());
                    if(downloads.failures[i]<2 && MayDownload(i)) next=2;
                }
                front.kind=CoverImage::Cover;
            }
            front.game=i;
            std::lock_guard lock(m_mutex);
            std::lock_guard plan(shelfcache::guard);
            m_busy=false;
            if(manual) {
                shelfcache::status=result;
                shelfcache::refresh=-1;
            }
            if(std::find(shelfcache::order.begin(),shelfcache::order.end(),i)==shelfcache::order.end()
                || shelfcache::stages[i]!=stage) continue;
            shelfcache::stages[i]=next;
            if(stage==1 && !manual) m_results.push_back(std::move(spine));
            if(ready) m_results.push_back(std::move(front));
        }
        return;
    }
