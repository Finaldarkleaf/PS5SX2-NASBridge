// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <mutex>
#include <string>
namespace nb {
struct Frame {
    std::string title, scope, hint, status, label[9], value[9];
    int selected=0;
};
inline Frame frame;
inline std::mutex lock;
inline std::atomic<bool> active{}, painted{};
inline std::atomic<unsigned> key{}, revision{};
inline int wrap(int i,int n) { return (i+n)%n; }
struct Pad {
    long long since=-1;
    unsigned last=0;
    bool block=false;
    bool poll(unsigned b,int trigger,long long now) {
        const bool held=(b&64) && (trigger>128 || (b&256));
        if(!held) since=-1;
        if(block) {
            if(!(b&0xfff8) && trigger<64) block=false;
            last=b;
            return true;
        }
        if(active) {
            unsigned edge=b&~last&0xfcf8;
            last=b;
            if(edge && !(edge&(edge-1))) key.store(edge);
            return true;
        }
        if(!held) return false;
        if(since<0) since=now;
        if(now-since>=2000) {
            block=true;
            since=-1;
            key=0;
            active=true;
        }
        return true;
    }
};
}
