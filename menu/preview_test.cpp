// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <fstream>
#include <iterator>
#include "model.h"
#include "fe_text.h"
#include "NBPaint.h"
#include "NBPreview.h"
std::vector<uint8_t> readFont(const char* file) {
    std::ifstream stream(file,std::ios::binary);
    return {std::istreambuf_iterator<char>(stream),{}};
}
int main() {
    auto text=readFont("upstream/bin/resources/fonts/Roboto-Regular.ttf");
    auto icons=readFont("upstream/bin/resources/fonts/promptfont.otf");
    fe::Fonts font;
    assert(font.Init(text.data(),text.size(),icons.data(),icons.size()));
    nb::Frame f;
    f.title="Graphics";f.game="Harry Potter and the Prisoner of Azkaban";
    f.label[0]="Resolution";f.value[0]="4x";
    f.label[1]=std::string(160,'W');f.restart[1]=true;
    f.label[8]="Last row";f.status="Apply on resume";
    nb::Image image{360,270,std::vector<uint32_t>(360*270,0xff00aaff)};
    auto pixels=nb::compose(f,image,font);
    assert(pixels->size()==nb::width*nb::height && !pixels->front());
    assert((*pixels)[305*nb::width+224]==0xff00aaff);
    assert((*pixels)[200*nb::width+510]==0xffffe9e4);
    f.selected=8;f.states=true;f.confirm=true;
    pixels=nb::compose(f,{},font);
    assert((*pixels)[(200+8*58)*nb::width+510]==0xff8fd5ff);
    std::string file="/tmp/state-test.p2s";
    std::ofstream(file)<<"original";
    assert(nb::preview(file,image,true));
    nb::Image copy;
    assert(nb::preview(file,copy,false) && image.pixels==copy.pixels);
    std::ofstream(file)<<"replacement";
    assert(!nb::preview(file,copy,false));
    std::ofstream(file+".nbpreview")<<"bad";
    assert(!nb::preview(file,copy,false));
    std::remove(file.c_str());std::remove((file+".nbpreview").c_str());
    std::puts("Quick Settings verified: font, composition, selection, preview round trip, replaced and broken previews");
}
