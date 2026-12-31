#include "../src/vice_breaks.hpp"
#include <cassert>
#include <cstdio>
int main(){
    using viceair::BreakPolicy;
    BreakPolicy b;
    b.request(0,2,6); assert(!b.claim(1,2,6));
    b.request(1,0,3); assert(!b.claim(1,1,3));
    b.request(0,1,3); assert(!b.claim(0,1,4));
    b.request(2,1,7); b.blocked=true;assert(!b.claim(2,1,7));
    b.blocked=false;assert(!b.claim(2,1,7));
    b.request(2,1,7);assert(b.claim(2,1,7));assert(!b.claim(2,1,7));
    b.timed=true;assert(!b.accept(true,1,120));assert(b.accept(false,2,120));
    assert(!b.accept(false,2,130));assert(b.accept(false,2,720120));
    b.timed=false;assert(b.accept(true,1,120));assert(!b.news);
    assert(!b.advance(true,true,true));assert(!b.advance(false,true,false));
    assert(!b.advance(false,false,true));assert(b.advance(false,true,true));
    assert(!b.right(true,true,false));assert(!b.right(false,false,false));
    assert(!b.right(true,false,true));assert(b.right(true,false,false));
    b.reset();assert(!b.timed && b.pending==-1 && b.accept(false,2,720121));
    puts("PASS R5 station ownership, break selection, news cooldown, no double skip and phone input");
}
