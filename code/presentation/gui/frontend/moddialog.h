#pragma once
#include <modlist.h>
#include <p3d/font.hpp>
#include <p3d/shader.hpp>
#include <p3d/matrixstack.hpp>
#include <p3d/utility.hpp>
#include <Screen.h>
#include <Text.h>

bool RestartWithMods();

class ModDialog
{
    ModList draft;
    Scrooby::Screen* screen;
    Scrooby::Text* label;
    tShader* panel;
    int cursor=0, first=0, grabbed=-1;
    bool readable, dirty=false, restarting=false;
    const char* error=nullptr;
    static constexpr int visible=6;

    void Box(float x,float y,float w,float h,tColour colour)
    {
        rmt::Vector v[4]={{x,y,0},{x+w,y,0},{x,y-h,0},{x+w,y-h,0}};
        auto* stream=p3d::pddi->BeginPrims(panel->GetShader(),PDDI_PRIM_TRISTRIP,PDDI_V_C,4);
        for(auto& point:v) stream->Vertex(&point,colour);
        p3d::pddi->EndPrims(stream);
    }

    void Draw(tFont* font)
    {
        if(!font) return;
        const tColour ink(22,25,53), white(255,255,255), yellow(255,216,54), muted(171,190,218);
        const auto old=font->GetColour();
        p3d::stack->Push();
        p3d::stack->LoadIdentity();
        p3d::stack->Translate(0,0,0.5f);
        p3d::stack->Scale(0.001f,0.001f,1);
        auto text=[&](float x,float y,float size,float width,tColour colour,const char* value) {
            float scale=size/font->GetFontSize();
            float length=font->GetTextWidth(value);
            if(length*scale>width) scale=width/length;
            p3d::stack->Push();
            p3d::stack->Translate(x,y,0);
            p3d::stack->Scale(scale,scale,1);
            font->SetColour(colour);
            font->DisplayText(value,0);
            p3d::stack->Pop();
        };
        Box(-397,313,794,626,yellow);
        Box(-391,307,782,614,ink);
        const int count=(int)draft.rows.size();
        char buf[96];
        snprintf(buf,sizeof(buf),"MODS   %d / %d",cursor<count?cursor+1:count,count);
        text(-360,249,43,330,yellow,buf);
        text(4,247,22,352,muted,"TOP MOD WINS CONFLICTS");
        if(!count) text(-350,50,29,700,white,readable?"ADD MODS TO THE MODS FOLDER":"CANNOT READ MODS FOLDER");
        for(int i=first;i<count && i<first+visible;++i)
        {
            const auto& row=draft.rows[i];
            const float y=180.f-(i-first)*50.f;
            bool active=cursor==i;
            Box(-367,y+34,734,46,active?(grabbed>=0?tColour(88,230,200):yellow):tColour(40,48,83));
            snprintf(buf,sizeof(buf),"%02d",i+1);
            text(-351,y,24,57,active?ink:muted,buf);
            text(-282,y,29,510,active?ink:white,row.name.c_str());
            text(244,y,23,112,active?ink:row.enabled?yellow:muted,
                 !row.installed && row.enabled?"MISSING":row.enabled?"ON":"OFF");
        }
        Box(-367,-103,734,54,cursor==count?yellow:tColour(51,70,112));
        text(-345,-143,31,685,cursor==count?ink:white,restarting?"RESTARTING...":dirty?"APPLY AND RESTART":"CLOSE");
        text(-357,-203,23,712,white,grabbed>=0?"UP / DOWN   MOVE MOD":"UP / DOWN   SELECT      RIGHT   GRAB MOD");
        text(-357,-253,23,712,error?yellow:muted,error?error:
             grabbed>=0?"A   DROP       B   UNDO MOVE":"A   TOGGLE / SELECT       B   CANCEL");
        font->SetColour(old);
        p3d::stack->Pop();
    }
public:
    ModDialog(Scrooby::Screen* owner,Scrooby::Text* item):screen(owner),label(item),panel(new tShader())
    {
        panel->AddRef();
        panel->SetInt(PDDI_SP_SHADEMODE,PDDI_SHADE_GOURAUD);
        readable=draft.Scan();
        screen->modalContext=this;
        screen->drawModal=[](void* ctx){
            auto* dialog=static_cast<ModDialog*>(ctx);
            dialog->Draw(dialog->label->GetFont());
        };
    }
    ~ModDialog()
    {
        screen->drawModal=nullptr;
        screen->modalContext=nullptr;
        panel->Release();
    }
    bool Input(int message)
    {
        if(restarting) return true;
        const int count=(int)draft.rows.size();
        if(grabbed>=0)
        {
            if(message==GUI_MSG_CONTROLLER_BACK)
            {
                const int step=cursor<grabbed?1:-1;
                while(cursor!=grabbed && draft.Move(cursor,step)) cursor+=step;
                grabbed=-1;
            }
            else if(message==GUI_MSG_CONTROLLER_SELECT || message==GUI_MSG_CONTROLLER_LEFT)
            {
                dirty=dirty || cursor!=grabbed;
                grabbed=-1;
            }
            else if(message==GUI_MSG_CONTROLLER_UP || message==GUI_MSG_CONTROLLER_DOWN)
            {
                const int step=message==GUI_MSG_CONTROLLER_UP?-1:1;
                if(draft.Move(cursor,step)) cursor+=step;
            }
        }
        else if(message==GUI_MSG_CONTROLLER_BACK) return false;
        else if(message==GUI_MSG_CONTROLLER_UP) cursor=cursor?cursor-1:count;
        else if(message==GUI_MSG_CONTROLLER_DOWN) cursor=cursor<count?cursor+1:0;
        else if(message==GUI_MSG_CONTROLLER_RIGHT && cursor<count) grabbed=cursor;
        else if(message==GUI_MSG_CONTROLLER_SELECT)
        {
            if(cursor<count)
            {
                auto& row=draft.rows[cursor];
                if(row.installed || row.enabled) { row.enabled=!row.enabled; dirty=true; }
            }
            else if(!dirty || !readable) return false;
            else if(!draft.Save()) error="SAVE FAILED - CHECK STORAGE ACCESS";
            else if(!RestartWithMods()) error="SAVED - PLEASE RESTART MANUALLY";
            else restarting=true;
        }
        if(cursor<count && cursor<first) first=cursor;
        if(cursor<count && cursor>=first+visible) first=cursor-visible+1;
        return true;
    }
};
