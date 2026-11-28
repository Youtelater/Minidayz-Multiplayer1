#include "minidayz/idle_autosave.hpp"
#include <cassert>
#include <limits>

int main(){
    using minidayz::persistence::IdleAutosave;
    IdleAutosave timer;
    // Continuous walking, including collision-held movement intent, never
    // triggers the expensive save even many intervals after it becomes due.
    for(int i=0;i<480;++i)assert(!timer.update(0.25f,true));
    assert(!timer.update(0.25f,false));
    assert(!timer.update(0.25f,true)); // interruption resets idle
    assert(!timer.update(0.25f,false));
    assert(timer.update(0.25f,false)); // pending save runs once settled
    timer.reset();
    for(int i=0;i<59;++i)assert(!timer.update(0.25f,false));
    assert(timer.update(0.25f,false)); // normal stationary autosave
    timer.reset();
    timer.request_retry();
    assert(!timer.update(0.25f,true));
    assert(!timer.update(0.25f,false));
    assert(timer.update(0.25f,false));
    timer.reset();
    assert(!timer.update(std::numeric_limits<float>::quiet_NaN(),false));
    assert(!timer.update(-1.0f,false));
}
