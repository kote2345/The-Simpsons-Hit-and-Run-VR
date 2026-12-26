#include <sound/soundrenderer/soundrenderingmanager.h>

namespace Sound {

#pragma GCC push_options
#pragma GCC optimize("O1")
void daSoundRenderingManager::RunSoundEffectScripts( void )
{
    SetCurrentNameSpace( GetSoundNamespace() );
    GetSoundManager()->GetSoundLoader()->SetCurrentCluster( SC_ALWAYS_LOADED );
    #include "frontend.inl"
    #include "collide.inl"
    if(!RunModSoundScript("carsound")) {
    #include "carsound.inl"
    }
    if(!RunModSoundScript("world")) {
    #include "world.inl"
    }
    GetSoundManager()->GetSoundLoader()->SetCurrentCluster( SC_INGAME );
    #include "positionalsounds.inl"
}
#pragma GCC pop_options

}
