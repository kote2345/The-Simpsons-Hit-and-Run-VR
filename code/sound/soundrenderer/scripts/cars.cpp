#include <sound/soundrenderer/soundrenderingmanager.h>
#include <sound/avatar/carsoundparameters.h>
#include <modstream.h>
#include <SDL_log.h>
#include <string>
#include <cmath>

namespace Sound {

// The VR build compiles stock SPT files into C++. Read replacement scripts
// at the same point, while their namespace and loading cluster are active.
bool daSoundRenderingManager::RunModSoundScript(const char* name, bool tuning)
{
    char path[128];
    snprintf(path,sizeof(path),"sound/scripts/%s.spt",name);
    SharModFile file={};
    const char* redirect=nullptr;
    int result=shar_ModTakeResolved(path,&file,&redirect);
    if(result!=SHAR_MOD_FILE) return result==SHAR_MOD_MISSING;
    ModStream stream(file);
    if(file.size>16*1024*1024 || stream.Seek(0,SEEK_SET)<0) return false;
    std::string text(file.size,'\0');
    if(file.size && stream.Read(&text[0],1,file.size)!=file.size) return false;
    size_t pos=0;
    auto token=[&]() -> std::string {
        for(;;) {
            pos=text.find_first_not_of(" \t\r\n,",pos);
            if(pos==std::string::npos) return {};
            if(text.compare(pos,2,"//")) break;
            pos=text.find('\n',pos);
        }
        char ch=text[pos++];
        if(strchr("{}()",ch)) return std::string(1,ch);
        bool quoted=ch=='"';
        size_t start=quoted?pos:pos-1;
        pos=text.find_first_of(quoted?"\"":" \t\r\n,{}()",pos);
        std::string value=text.substr(start,pos-start);
        if(quoted && pos!=std::string::npos) ++pos;
        return value;
    };
    unsigned loaded=0;
    while(token()=="create") {
        std::string type=token();
        if(token()!="named") break;
        std::string id=token();
        if(id.empty() || token()!="{") break;
        daSoundResourceData* sound=nullptr;
        carSoundParameters* car=nullptr;
        if(!m_pCurrentNameSpace->GetInstance(id.c_str())) {
            if(tuning && type=="carSoundParameters") car=&Create<carSoundParameters>(id.c_str());
            if(!tuning && type=="daSoundResourceData") sound=&Create<daSoundResourceData>(id.c_str());
            if(car || sound) ++loaded;
        }
        unsigned files=0;
        for(;;) {
            std::string op=token();
            if(op.empty() || op=="}" || token()!="(") break;
            std::string a=token(),b,c;
            if(a==")") continue;
            b=token();
            if(b!=")") {
                c=token();
                if(c!=")" && token()!=")") break;
            }
            float x=strtof(a.c_str(),nullptr),y=strtof(b.c_str(),nullptr),z=strtof(c.c_str(),nullptr);
            if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)) continue;
            if(sound) {
                if(op=="AddFilename" && files<DASound_MaxNumSoundResourceFiles) {
                    sound->AddFilename(a.c_str(),b==")"?1.f:y);
                    ++files;
                }
                if(op=="SetStreaming") sound->SetStreaming(a=="true" || a=="1");
                if(op=="SetLooping") sound->SetLooping(a=="true" || a=="1");
                if(op=="SetTrim") sound->SetTrim(x);
            }
            if(!car) continue;
#define CLIP(method) if(op==#method) car->method(a.c_str())
            CLIP(SetEngineClipName); CLIP(SetEngineIdleClipName); CLIP(SetHornClipName);
            CLIP(SetDamagedEngineClipName); CLIP(SetOverlayClipName);
            CLIP(SetRoadSkidClipName); CLIP(SetDirtSkidClipName);
#undef CLIP
            if(op=="SetReversePitchRange") car->SetReversePitchRange(x,y);
            if(op=="SetReversePitchCapKmh") car->SetReversePitchCapKmh(x);
            if(op=="SetIdleEnginePitch") car->SetIdleEnginePitch(x);
            if(op=="SetAttackTimeMsecs") car->SetAttackTimeMsecs(x);
            if(op=="SetDelayTimeMsecs" && x>=0 && x<1e6f) car->SetDelayTimeMsecs((unsigned)x);
            if(op=="SetDecayTimeMsecs") car->SetDecayTimeMsecs(x);
            if(op=="SetDecayFinishTrim") car->SetDecayFinishTrim(x);
            if(op=="SetDownshiftDamperSize") car->SetDownshiftDamperSize(x);
            if(x>=1 && x<=6) {
                if(op=="SetShiftPoint") car->SetShiftPoint((unsigned)x,y);
                if(op=="SetGearPitchRange") car->SetGearPitchRange((unsigned)x,y,z);
                if(op=="SetGearShiftPitchDrop") car->SetGearShiftPitchDrop((unsigned)x,y);
            }
        }
    }
    SDL_Log("Mod audio: %s loaded %u objects",path,loaded);
    return loaded || !file.size;
}

#pragma GCC push_options
#pragma GCC optimize("01")
void daSoundRenderingManager::RunCarSoundScripts( void )
{
    SoundLoader* loader = GetSoundManager()->GetSoundLoader();
    SetCurrentNameSpace( GetSoundNamespace() );
    loader->SetCurrentCluster( SC_BART_V );
    #include "bart_v.inl"
    loader->SetCurrentCluster( SC_APU_V );
    #include "apu_v.inl"
    loader->SetCurrentCluster( SC_SNAKE_V );
    #include "snake_v.inl"
    loader->SetCurrentCluster( SC_HOMER_V );
    #include "homer_v.inl"
    loader->SetCurrentCluster( SC_FAMIL_V );
    #include "famil_v.inl"
    loader->SetCurrentCluster( SC_GRAMP_V );
    #include "gramp_v.inl"
    loader->SetCurrentCluster( SC_CLETU_V );
    #include "cletu_v.inl"
    loader->SetCurrentCluster( SC_WIGGU_V );
    #include "wiggu_v.inl"
    loader->SetCurrentCluster( SC_MARGE_V );
    #include "marge_v.inl"
    loader->SetCurrentCluster( SC_SMITH_V );
    #include "smith_v.inl"
    loader->SetCurrentCluster( SC_ZOMBI_V );
    #include "zombi_v.inl"
    loader->SetCurrentCluster( SC_CVAN );
    #include "cvan.inl"
    loader->SetCurrentCluster( SC_COMPACTA );
    #include "compacta.inl"
    loader->SetCurrentCluster( SC_COMIC_V );
    #include "comic_v.inl"
    loader->SetCurrentCluster( SC_SKINN_V );
    #include "skinn_v.inl"
    loader->SetCurrentCluster( SC_CCOLA );
    #include "ccola.inl"
    loader->SetCurrentCluster( SC_CSEDAN );
    #include "csedan.inl"
    loader->SetCurrentCluster( SC_CPOLICE );
    #include "cpolice.inl"
    loader->SetCurrentCluster( SC_CCELLA );
    #include "ccella.inl"
    loader->SetCurrentCluster( SC_CCELLB );
    #include "ccellb.inl"
    loader->SetCurrentCluster( SC_CCELLC );
    #include "ccellc.inl"
    loader->SetCurrentCluster( SC_CCELLD );
    #include "ccelld.inl"
    loader->SetCurrentCluster( SC_MINIVANA );
    #include "minivana_v.inl"
    loader->SetCurrentCluster( SC_PICKUPA );
    #include "pickupa.inl"
    loader->SetCurrentCluster( SC_TAXIA );
    #include "taxia_v.inl"
    loader->SetCurrentCluster( SC_SPORTSA );
    #include "sportsa.inl"
    loader->SetCurrentCluster( SC_SPORTSB );
    #include "sportsb.inl"
    loader->SetCurrentCluster( SC_SUVA );
    #include "suva.inl"
    loader->SetCurrentCluster( SC_WAGONA );
    #include "wagona.inl"
    loader->SetCurrentCluster( SC_HBIKE_V );
    if(!RunModSoundScript("hbike_v")) {
    #include "hbike_v.inl"
    }
    loader->SetCurrentCluster( SC_BURNS_V );
    #include "burns_v.inl"
    loader->SetCurrentCluster( SC_HONOR_V );
    #include "honor_v.inl"
    loader->SetCurrentCluster( SC_CARMOR );
    #include "carmor.inl"
    loader->SetCurrentCluster( SC_CCURATOR );
    #include "ccurator.inl"
    loader->SetCurrentCluster( SC_CHEARS );
    #include "chears.inl"
    loader->SetCurrentCluster( SC_CKLIMO );
    #include "cklimo.inl"
    loader->SetCurrentCluster( SC_CLIMO );
    #include "climo.inl"
    loader->SetCurrentCluster( SC_CNERD );
    #include "cnerd.inl"
    loader->SetCurrentCluster( SC_FRINK_V );
    #include "frink_v.inl"
    loader->SetCurrentCluster( SC_CMILK );
    #include "cmilk.inl"
    loader->SetCurrentCluster( SC_CDONUT );
    #include "cdonut.inl"
    loader->SetCurrentCluster( SC_BBMAN_V );
    #include "bbman_v.inl"
    loader->SetCurrentCluster( SC_BOOKB_V );
    #include "bookb_v.inl"
    loader->SetCurrentCluster( SC_CARHOM_V );
    #include "carhom_v.inl"
    loader->SetCurrentCluster( SC_ELECT_V );
    #include "elect_v.inl"
    loader->SetCurrentCluster( SC_FONE_V );
    #include "fone_v.inl"
    loader->SetCurrentCluster( SC_GRAMR_V );
    #include "gramr_v.inl"
    loader->SetCurrentCluster( SC_MOE_V );
    #include "moe_v.inl"
    loader->SetCurrentCluster( SC_MRPLO_V );
    #include "mrplo_v.inl"
    loader->SetCurrentCluster( SC_OTTO_V );
    #include "otto_v.inl"
    loader->SetCurrentCluster( SC_PLOWK_V );
    #include "plowk_v.inl"
    loader->SetCurrentCluster( SC_SCORP_V );
    #include "scorp_v.inl"
    loader->SetCurrentCluster( SC_WILLI_V );
    #include "willi_v.inl"
    loader->SetCurrentCluster( SC_SEDANA );
    #include "sedana.inl"
    loader->SetCurrentCluster( SC_SEDANB );
    #include "sedanb.inl"
    loader->SetCurrentCluster( SC_CBLBART );
    #include "cblbart.inl"
    loader->SetCurrentCluster( SC_CCUBE );
    #include "ccube.inl"
    loader->SetCurrentCluster( SC_CDUFF );
    #include "cduff.inl"
    loader->SetCurrentCluster( SC_CNONUP );
    #include "cnonup.inl"
    loader->SetCurrentCluster( SC_LISA_V );
    #include "lisa_v.inl"
    loader->SetCurrentCluster( SC_KRUST_V );
    #include "krust_v.inl"
    loader->SetCurrentCluster( SC_COFFIN );
    #include "coffin.inl"
    loader->SetCurrentCluster( SC_HALLO );
    #include "hallo.inl"
    loader->SetCurrentCluster( SC_SHIP );
    #include "ship.inl"
    loader->SetCurrentCluster( SC_WITCHCAR );
    #include "witchcar.inl"
    loader->SetCurrentCluster( SC_HUSKA );
    #include "huska.inl"
    loader->SetCurrentCluster( SC_ATV_V );
    #include "atv_v.inl"
    loader->SetCurrentCluster( SC_DUNE_V );
    #include "dune_v.inl"
    loader->SetCurrentCluster( SC_HYPE_V );
    #include "hype_v.inl"
    loader->SetCurrentCluster( SC_KNIGH_V );
    #include "knigh_v.inl"
    loader->SetCurrentCluster( SC_MONO_V );
    if(!RunModSoundScript("mono_v")) {
    #include "mono_v.inl"
    }
    loader->SetCurrentCluster( SC_OBLIT_V );
    #include "oblit_v.inl"
    loader->SetCurrentCluster( SC_ROCKE_V );
    #include "rocke_v.inl"
    loader->SetCurrentCluster( SC_AMBUL );
    #include "ambul.inl"
    loader->SetCurrentCluster( SC_BURNSARM );
    #include "burnsarm.inl"
    loader->SetCurrentCluster( SC_FISHTRUC );
    #include "fishtruc.inl"
    loader->SetCurrentCluster( SC_GARBAGE );
    #include "garbage.inl"
    loader->SetCurrentCluster( SC_ICECREAM );
    #include "icecream.inl"
    loader->SetCurrentCluster( SC_ISTRUCK );
    #include "istruck.inl"
    loader->SetCurrentCluster( SC_NUCTRUCK );
    #include "nuctruck.inl"
    loader->SetCurrentCluster( SC_PIZZA );
    #include "pizza.inl"
    loader->SetCurrentCluster( SC_SCHOOLBU );
    #include "schoolbu.inl"
    loader->SetCurrentCluster( SC_VOTETRUC );
    #include "votetruc.inl"
    loader->SetCurrentCluster( SC_GLASTRUC );
    #include "glastruc.inl"
    loader->SetCurrentCluster( SC_CFIRE_V );
    #include "cfire_v.inl"
    loader->SetCurrentCluster( SC_CBONE );
    #include "cbone.inl"
    loader->SetCurrentCluster( SC_REDBRICK );
    #include "redbrick.inl"
}
#pragma GCC pop_options

}
