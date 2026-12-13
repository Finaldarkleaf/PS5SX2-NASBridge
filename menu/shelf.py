# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
base=Path("upstream/ps5/frontend")
(base/"shelf.h").write_bytes(Path("menu/shelf.h").read_bytes())
(base/"NBProfiles.h").write_bytes(Path("menu/NBProfiles.h").read_bytes())
def change(s,old,new):
    assert s.count(old)==1, (old,s.count(old))
    return s.replace(old,new)
h=base/"fe_options.h"
h.write_text(change(h.read_text(),"\n\t};\n\n\tenum class From","\n\t\tSmbShare,\n\t};\n\n\tenum class From"))
o=base/"fe_options.cpp"
s='#include "shelf.h"\nextern "C" const char* nb_profile_probe(int,bool);\nextern "C" bool nb_select_profile(int);\n'+o.read_text()
s=change(s,'add(Kind::NfsShares, "NFS shares");','''add(Kind::NfsShares, "NFS shares");
        add(Kind::SmbShare, "SMB share");''')
positions=['''return bridge::profile();''',
'''return bridge::config().address.empty()?From::Default:From::Own;''',
'''return std::string(nb_profile_probe(bridge::slot,false))+"   Left/Right: profile. Triangle: read test. R3: select for next restart. "+(bridge::config().editable?"Cross: edit guest smb://server/share/folder":"Edit "+bridge::target()+" directly");''',
'return false;', 'return false;']
parts=s.split("case Kind::NfsShares:")
assert len(parts)==6
s=parts[0]+''.join("case Kind::SmbShare: "+code+"\n\t\tcase Kind::NfsShares:"+rest for code,rest in zip(positions,parts[1:]))
# Keep shared switch fallthroughs intact.
for group in ['case Kind::GameFolders:', 'case Kind::BiosFolder:']:
    marker=group+'\n\t\tcase Kind::SmbShare: return false;'
    s=change(s,marker,'case Kind::SmbShare: return false;\n\t\t'+group)
o.write_text(s)
a=base/"fe_app.cpp"
s='#include "shelf.h"\nextern "C" const char* nb_profile_probe(int,bool);\nextern "C" bool nb_select_profile(int);\n'+a.read_text()
s=change(s,'namespace fe\n{','''namespace fe
{
namespace {
enum class Entry { None, Search, Smb };
Entry entry=Entry::None;
std::string query;
int hits=0,hit=0;
}''')
start=s.index('if (url.empty()',s.index('m_qr_size = 0;'))
s=s[:start]+s[s.index('\n}',start):]
s=change(s,'else if (m_account.open)\n\t{\n\t\tUpdateAccount(in);','''else if (entry!=Entry::None)
    {
        UpdatePicker(dt,in);
        m_prev=in;
    }
    else if (m_account.open)
    {
        UpdateAccount(in);''')
start=s.index('// Triangle keeps')
end=s.index('// vk-285-114: Square',start)
s=s[:start]+'''else if(in.triangle && !m_prev.triangle && m_sheet_anim<0.05f && !m_games.empty())
            {
                entry=Entry::Search;
                m_picker=FolderPicker();
                m_picker.typing=m_cfg.text_entry.open && m_cfg.text_entry.open("Search games",query,false,100);
                m_picker.osk=!m_picker.typing;
                m_picker.osk_text=query;
                m_held=0;
            }
            '''+s[end:]
start=s.index('if (in.l1 && !m_prev.l1)',s.index('m_next_repeat +='))
end=s.index('if (((in.cross',start)
s=s[:start]+'''if((in.circle && !m_prev.circle) || dir || in.square) query.clear();
            if(!query.empty() && hits>0 && ((in.l1 && !m_prev.l1) || (in.r1 && !m_prev.r1)))
            {
                const int n=int(m_games.size()), d=in.l1?-1:1;
                for(int j=1;j<=n;j++) {
                    int i=(m_selected+j*d+n)%n;
                    if(!bridge::matches(m_games[i],query)) continue;
                    Step(i-m_selected);
                    m_scroll=float(i); m_scroll_vel=0;
                    hit=(hit+d+hits)%hits;
                    break;
                }
            } else {
            '''+s[start:end]+'''}
            '''+s[end:]
s=change(s,'hint("#L1", "#R1", Tr(Str::HintJump));','hint("#L1", "#R1", query.empty()?Tr(Str::HintJump):"Matches");')
s=change(s,'''if (m_qr_size > 0)
			hint(icon::Triangle, nullptr, Tr(m_qr_big ? Str::HintBack : Str::HintQrCode));''','''if(n>0) hint(icon::Triangle,nullptr,"Search");
        if(!query.empty()) hint(icon::Circle,nullptr,"Clear");''')
s=change(s,'if (sheet_e < 0.5f && account_e < 0.5f)','''if(!query.empty()) status=Fit(*m_fonts,query,36*k,W*0.13f)+"   "+(hits?std::to_string(hit+1)+" / "+std::to_string(hits):"No matches");
    if (sheet_e < 0.5f && account_e < 0.5f)''')
s=change(s,'// vk-285-118 (AI-assisted): the QR code large','''if(entry!=Entry::None && m_picker.osk) BuildPickerKeyboard(ui,W,H,k,accent);
    // vk-285-118 (AI-assisted): the QR code large''')
s=change(s,'if (((in.cross && !m_prev.cross)', '''if(!query.empty() && !hits && (in.cross || in.options)) { }
            else if (((in.cross && !m_prev.cross)''')
s=change(s,'// vk-285-135: the Folders rows:', '''if(row.kind==OptionsSheet::Kind::SmbShare) {
        if(pressed(in.left,m_prev.left)||pressed(in.right,m_prev.right)) {
            bridge::cycle(in.right?1:-1);Sound(Sfx::Move,0);return;
        }
        if(pressed(in.details,m_prev.details)) {
            bool ok=nb_select_profile(bridge::slot);
            if(ok) bridge::active=bridge::slot;
            m_sheet_status=ok?"Profile selected. Restart to connect.":"Check the profile or INI file";
            m_sheet_status_time=now;return;
        }
        if(pressed(in.triangle,m_prev.triangle)) { nb_profile_probe(bridge::slot,true); return; }
        if(pressed(in.cross,m_prev.cross) && bridge::config().editable) {
            entry=Entry::Smb;
            m_picker=FolderPicker();
            m_picker.osk_text=bridge::config().address.empty()?"smb://":bridge::config().address;
            m_picker.typing=m_cfg.text_entry.open && m_cfg.text_entry.open("Guest SMB address",m_picker.osk_text,false,255);
            m_picker.osk=!m_picker.typing;
        }
        return;
    }
    // vk-285-135: the Folders rows:''')
s=change(s,'r.kind == OptionsSheet::Kind::NfsShares;', 'r.kind == OptionsSheet::Kind::NfsShares || r.kind == OptionsSheet::Kind::SmbShare;')
s=change(s,'// vk-285-138 (AI-assisted; swordpdf:', '''if(entry!=Entry::None) {
        auto mode=entry;
        entry=Entry::None;
        m_released=false;
        if(r<=0) return;
        if(mode==Entry::Smb) {
            status(bridge::config().save(bridge::target(),text)?"Saved. R3 selects profile for next restart.":"Could not save. Check smb://server/share");
            return;
        }
        query=bridge::fold(text);
        hits=hit=0;
        if(query.empty()) return;
        for(int i=0;i<int(m_games.size());i++) {
            if(!bridge::matches(m_games[i],query)) continue;
            if(hits++==0) {
                Step(i-m_selected);
                m_scroll=float(i);m_scroll_vel=0;
            }
        }
        if(!hits) Sound(Sfx::Edge,0);
        return;
    }
    // vk-285-138 (AI-assisted; swordpdf:''')
s=change(s,'"NFS share", p.osk_page','entry==Entry::Search?"Search games":entry==Entry::Smb?"Guest SMB address":"NFS share", p.osk_page')
a.write_text(s)
