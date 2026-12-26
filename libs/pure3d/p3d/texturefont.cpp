//=============================================================================
// Copyright (c) 2002 Radical Games Ltd.  All rights reserved.
//=============================================================================


#include <p3d/texturefont.hpp>
#include <p3d/utility.hpp>
#include <p3d/chunkfile.hpp>
#include <p3d/file.hpp>
#include <constants/chunkids.hpp>
#include <p3d/shader.hpp>
#include <p3d/texture.hpp>
#include <p3d/unicode.hpp>
#include <p3d/matrixstack.hpp>

#include <string.h>
#if defined(SRR2_OPENXR_PLATFORM_WIN32)
#include <windows.h>
#endif
static const unsigned TEXTURE_FONT_VERSION = 0;

const unsigned int BACKGROUND_GLYPH_INDEX = 0;

//**************************************************************
// Class tTextureGlyph
//**************************************************************
tTextureGlyph::tTextureGlyph() :
    tFontGlyph(),
    textureNum(0),
    bottomLeft(0.0f,0.0f),
    topRight(1.0f,1.0f)
{
}

tTextureGlyph::~tTextureGlyph()
{
}

//**************************************************************
// Class tTextureFont
//**************************************************************
tTextureFont::tTextureFont():
    fontSize(0.0f),
    fontWidth(0.0f),
    fontHeight(0.0f),
    fontBaseLine(0.0f),
    lineSpacing(0.0f),
    colour(255,255,255,255),
    shader(NULL),
    numTextures(0),
    textures(NULL),
    missingGlyph(0), // for srr2 we define char 1 as rectangle, (note char 0 is space)
    numGlyphs(0),
    glyphs(NULL),
    mGlyphCodes(NULL)
{  
}

tTextureFont::~tTextureFont()
{
    tRefCounted::Release(shader);
    for(unsigned int i = 0; i < numTextures; i++)
    {
        tRefCounted::Release(textures[i]);
    }
    delete[] textures;
    delete[] glyphs;
    delete[] mGlyphCodes;
}

float 
tTextureFont::GetTextHeight(const P3D_UNICODE* text) const
{
    if (!text)
    {
        return 0.0f;
    }

    float height = fontHeight;
    float lineHeight = fontHeight + lineSpacing;

    unsigned int currChar = 0;
    while(text[currChar])
    {
        if (text[currChar]==(P3D_UNICODE)'\n')
        {
            height += lineHeight;
        }
        currChar++;
    }
    return height;
}

float 
tTextureFont::GetTextWidth(const P3D_UNICODE* text) const
{
    if (!text)
    {
        return 0.0f;
    }

    float maxWidth = 0.0f;
    float width = 0.0f;
    unsigned int currChar = 0;

    while(text[currChar])
    {
        width = GetLineWidth(&text[currChar]);
        if (width>maxWidth)
        {
            maxWidth = width;
        }
        
        while ((text[currChar]) && (text[currChar]!=(P3D_UNICODE)'\n'))
        {
            currChar++;
        }
        if( text[currChar] == (P3D_UNICODE)'\n' )
        {
            currChar++;
        }
    }
    return maxWidth;
}


void 
tTextureFont::SetShader(tShader* s)
{ 
    tRefCounted::Assign(shader,s); 
}


bool
tTextureFont::SetMissingLetter(P3D_UNICODE code)
{
    int newMissingGlyph = FindGlyph(code);
    if (newMissingGlyph >= 0)
    {
        missingGlyph = newMissingGlyph;
        return true;
    }
    return false;
}

float 
tTextureFont::GetLineWidth(const P3D_UNICODE* text) const
{
    if ((!text)||(!text[0])||(text[0]==(P3D_UNICODE)'\n'))
    {
        return 0.0f;
    }

    float width = 0.0f;
    unsigned int currChar = 0;
    int currGlyph;

    while ((text[currChar]) && (text[currChar] != (P3D_UNICODE)'\n'))
    {
        currGlyph = FindGlyph(text[currChar]);
        if (currGlyph >= 0)
        {
            width += glyphs[currGlyph].GetAdvance();
        }
        else
        {
            width += glyphs[missingGlyph].GetAdvance();
        }
        currChar++;
    }

    return width;
}

void 
tTextureFont::DisplayLine(const P3D_UNICODE* text, int formatting) const
{
    if ((!text)||(!text[0])||(text[0]==(P3D_UNICODE)'\n'))
    {
        return;
    }

    unsigned int currChar = 0;
    int currGlyph = 0; 
    float x = 0.0f;
    float width = 0.0f;
    int totalGlyphs = 0;


    p3d::stack->Push();
    p3d::stack->Translate((formatting & CENTRE_X) ? -GetLineWidth(text) / 2.0f : 0.0f, fontBaseLine-fontHeight, 0.0f);
       
    // Render all the letters from each texture at the same time
    for(unsigned int currTex = 0; currTex < numTextures; currTex++)
    {
        currChar = 0;
        int vertCount = 0;
        while ((text[currChar]) && (text[currChar]!=(P3D_UNICODE)'\n'))
        {
            currGlyph = FindGlyph(text[currChar]);
            if ((!currGlyph) || (currGlyph == -1))
            {
                currGlyph = missingGlyph;
            }        
            if ( glyphs[currGlyph].GetTextureNum() == currTex )
            {
                vertCount += 6;
            }
            currChar++;
        }
        totalGlyphs += vertCount;;

        if (vertCount>0)
        {
            currChar = 0;
            x = 0.0f;
            shader->SetTexture(PDDI_SP_BASETEX,textures[currTex]);
            pddiPrimStream* stream = p3d::pddi->BeginPrims(shader->GetShader(), PDDI_PRIM_TRIANGLES, PDDI_V_CT, vertCount);
            while ((text[currChar]) && (text[currChar]!=(P3D_UNICODE)'\n'))
            {
                currGlyph = FindGlyph(text[currChar]);
                if ((!currGlyph) || (currGlyph == -1))
                {
                    currGlyph = missingGlyph;
                }        
                if ( glyphs[currGlyph].GetTextureNum() == currTex )
                {
                    DrawGlyph(stream, currGlyph, x + glyphs[currGlyph].GetLeftBearing());
                }
                x += glyphs[currGlyph].GetAdvance();
                currChar++;
            }
            p3d::pddi->EndPrims(stream);
        }
    }

    // Render all the spaces between letters
    currChar = 0;
    currGlyph = 0;
    x = 0.0f;
    shader->SetTexture(PDDI_SP_BASETEX,textures[0]);
    pddiPrimStream* stream = p3d::pddi->BeginPrims(shader->GetShader(), PDDI_PRIM_TRIANGLES, PDDI_V_CT, totalGlyphs + 6);
    while ((text[currChar]) && (text[currChar]!=(P3D_UNICODE)'\n'))
    {
        currGlyph = FindGlyph(text[currChar]);
        // FindGlyph returns -1 for codes absent from the font (e.g. localized
        // text outside the glyph table). Indexing glyphs[-1] reads out of
        // bounds and crashes; the other loops in this function already guard
        // both cases.
        if ((!currGlyph) || (currGlyph == -1))
        {
            currGlyph = missingGlyph;
        }
        width += glyphs[currGlyph].GetLeftBearing();
        DrawBlank(stream, x, width);
        x += glyphs[currGlyph].GetWidth() + width;
        width = glyphs[currGlyph].GetRightBearing();
        currChar++;
    }
    DrawBlank(stream, x, width);
    p3d::pddi->EndPrims(stream);

    p3d::stack->Pop();
}

int 
tTextureFont::FindGlyph(P3D_UNICODE code) const
{
    int startPos = 0;
    int endPos = numGlyphs-1;
    int currPos = (endPos-startPos)/2;
    
    if (mGlyphCodes[startPos] == code)  return startPos;
    if (mGlyphCodes[endPos]   == code)  return endPos;

    while (((endPos - startPos) > 1)      &&
           (mGlyphCodes[startPos] < code) &&
           (mGlyphCodes[endPos]   > code))
    {
        if (mGlyphCodes[currPos] == code)
        {
            return currPos;
        }
        else
        {
            if (mGlyphCodes[currPos] < code)  startPos = currPos;
            else                              endPos   = currPos;

            currPos = startPos + ((endPos - startPos) / 2);
        }
    }

    if (mGlyphCodes[currPos] == code)  return currPos;

    return -1;
}

void 
tTextureFont::DrawGlyph(pddiPrimStream* buffer, unsigned int glyphIndex, float x) const
{
    float h = fontHeight;
    float w = glyphs[glyphIndex].GetWidth();

    float u0 = glyphs[glyphIndex].GetBottomLeft().u;
    float u1 = glyphs[glyphIndex].GetTopRight().u;
    float v0 = glyphs[glyphIndex].GetBottomLeft().v;
    float v1 = glyphs[glyphIndex].GetTopRight().v;

    tColour c=colour;

    // 0
    buffer->Colour(c);
    buffer->UV(u0, v0);
    buffer->Coord(x,0.0f,0.0f);

    // 1
    buffer->Colour(c);
    buffer->UV(u0, v1);
    buffer->Coord(x,h,0.0f);

    // 2
    buffer->Colour(c);
    buffer->UV(u1, v1);
    buffer->Coord(x + w,h,0.0f);

    // 0
    buffer->Colour(c);
    buffer->UV(u0, v0);
    buffer->Coord(x,0.0f,0.0f);

    // 2
    buffer->Colour(c);
    buffer->UV(u1, v1);
    buffer->Coord(x + w,h,0.0f);
    
    // 3
    buffer->Colour(c);
    buffer->UV(u1, v0);
    buffer->Coord(x + w,0.0f,0.0f);
}

void 
tTextureFont::DrawBlank(pddiPrimStream* buffer, float x, float width) const 
{
    float h = fontHeight;
    float w = width;

    float u0 = glyphs[BACKGROUND_GLYPH_INDEX].GetBottomLeft().u;
    float u1 = glyphs[BACKGROUND_GLYPH_INDEX].GetTopRight().u;
    float v0 = glyphs[BACKGROUND_GLYPH_INDEX].GetBottomLeft().v;
    float v1 = glyphs[BACKGROUND_GLYPH_INDEX].GetTopRight().v;

    tColour c=colour;

    // 0
    buffer->Colour(c);
    buffer->UV(u0, v0);
    buffer->Coord(x,0.0f,0.0f);

    // 1
    buffer->Colour(c);
    buffer->UV(u0, v1);
    buffer->Coord(x,h,0.0f);

    // 2
    buffer->Colour(c);
    buffer->UV(u1, v1);
    buffer->Coord(x + w,h,0.0f);

    // 0
    buffer->Colour(c);
    buffer->UV(u0, v0);
    buffer->Coord(x,0.0f,0.0f);

    // 2
    buffer->Colour(c);
    buffer->UV(u1, v1);
    buffer->Coord(x + w,h,0.0f);
    
    // 3
    buffer->Colour(c);
    buffer->UV(u1, v0);
    buffer->Coord(x + w,0.0f,0.0f);
}

//**************************************************************
// Class tTextureGlyph
//**************************************************************
tTextureFontLoader::tTextureFontLoader() : tSimpleChunkHandler(Pure3D::Font::TEXTURE_FONT)
{
}

tEntity* 
tTextureFontLoader::LoadObject(tChunkFile* f, tEntityStore* store)
{
    unsigned int version = f->GetLong();
    P3DASSERT((unsigned)version == TEXTURE_FONT_VERSION);

    char buf[256];

    tTextureFont* font = new tTextureFont;

    f->GetPString(buf);
    font->SetName(buf);

    f->GetPString(buf);
    tShader* shader = p3d::find<tShader>(store, buf);
    if (!shader)
    {
        shader = new tShader;
        shader->SetInt(PDDI_SP_ISLIT,0);
        shader->SetInt(PDDI_SP_BLENDMODE,PDDI_BLEND_ALPHA);
        shader->SetInt(PDDI_SP_FILTER,PDDI_FILTER_BILINEAR);
        shader->SetInt(PDDI_SP_ALPHATEST, 0);
    }
    font->SetShader(shader);

    font->fontSize = f->GetFloat();
    font->fontWidth = f->GetFloat();
    font->fontHeight = f->GetFloat();
    font->fontBaseLine = f->GetFloat();

    font->numTextures = (unsigned int)f->GetLong();
    P3DASSERT(font->numTextures);
    font->textures = new tTexture*[font->numTextures];
    memset(font->textures,0,sizeof(tTexture*)*font->numTextures);

    tTextureLoader* loader = dynamic_cast<tTextureLoader*>(p3d::loadManager->GetP3DHandler()->GetHandler(Pure3D::Texture::TEXTURE));
    loader->AddRef();

    unsigned int currTex = 0;
    while(f->ChunksRemaining())
    {
        switch(f->BeginChunk())
        {
            case Pure3D::Texture::TEXTURE:
            {
                P3DASSERT(currTex<font->numTextures);
                tTexture* texture = loader->LoadTexture(f);
                tRefCounted::Assign(font->textures[currTex],texture);
                currTex++;
                break;
            }
            case Pure3D::Font::TEXTURE_GLYPH_LIST:
            {
                P3DASSERT(!font->glyphs);
                if (font->glyphs)
                {
                    delete[] font->glyphs;
                    delete[] font->mGlyphCodes;
                }
                font->numGlyphs = f->GetLong();
                P3DASSERT(font->numGlyphs>0);
                font->glyphs = new tTextureGlyph[font->numGlyphs];
                font->mGlyphCodes = new unsigned short[font->numGlyphs];

                for(unsigned int i = 0; i < font->numGlyphs; i++)
                {
                    font->glyphs[i].textureNum = f->GetLong();
                    font->glyphs[i].bottomLeft.u = f->GetFloat();
                    font->glyphs[i].bottomLeft.v = f->GetFloat();
                    font->glyphs[i].topRight.u = f->GetFloat();
                    font->glyphs[i].topRight.v = f->GetFloat();
                    font->glyphs[i].leftBearing = f->GetFloat();
                    font->glyphs[i].rightBearing = f->GetFloat();
                    font->glyphs[i].width = f->GetFloat();
                    font->glyphs[i].advance = f->GetFloat();
                    font->glyphs[i].code = (unsigned int)f->GetLong();
                    font->mGlyphCodes[i] = font->glyphs[i].code;
                }
                break;
            }
            default:
                break;
        }
        f->EndChunk();
    }
    loader->Release();

#if defined(SRR2_OPENXR_PLATFORM_WIN32)
    AddRussianGlyphs(font);
#endif
    font->SetMissingLetter(0x7f7f); // special character rendered as rectangle by the font for srr2 xbox tcr
    return font;
}

#if defined(SRR2_OPENXR_PLATFORM_WIN32)
// A mod can replace the UI font while keeping localized base-game strings.
// Append a texture page only for letters the supplied font cannot display.
void tTextureFontLoader::AddRussianGlyphs(tTextureFont* font)
{
    if(!font->numGlyphs || !font->numTextures || font->fontHeight<=0)return;
    wchar_t letters[66];
    int count=0;
    for(int c=0x401;c<=0x451;++c)
    {
        if(c!=0x401 && c!=0x451 && (c<0x410 || c>0x44f))continue;
        if(font->FindGlyph(c)<0)letters[count++]=static_cast<wchar_t>(c);
    }
    if(!count)return;

    const int side=512, cellHeight=56;
    HDC dc=CreateCompatibleDC(nullptr);
    if(!dc)return;
    BITMAPINFO info={};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=side;
    info.bmiHeader.biHeight=-side;
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    void* pixels=nullptr;
    HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    HFONT face=CreateFontW(-42,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,RUSSIAN_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Arial");
    tTexture* page=nullptr;
    int widths[66]={};
    if(bitmap && pixels && face)
    {
        SelectObject(dc,bitmap);
        SelectObject(dc,face);
        memset(pixels,0,side*side*4);
        SetTextColor(dc,RGB(255,255,255));
        SetBkMode(dc,TRANSPARENT);
        bool ok=true;
        for(int i=0;i<count;++i)
        {
            SIZE size={};
            if(!GetTextExtentPoint32W(dc,letters+i,1,&size) || size.cx>58 ||
               size.cy>cellHeight-2 || !TextOutW(dc,(i%8)*64+2,
               (i/8)*cellHeight+(cellHeight-size.cy)/2,letters+i,1))
            {
                ok=false;
                break;
            }
            widths[i]=size.cx+2;
        }
        GdiFlush();
        if(ok)
        {
            page=new tTexture;
            page->AddRef();
            pddiLockInfo* lock=page->Create(side,side,32,8,1)?page->Lock(0):nullptr;
            if(lock)
            {
                for(int y=0;y<side;++y)
                {
                    unsigned* row=reinterpret_cast<unsigned*>(static_cast<char*>(lock->bits)+y*lock->pitch);
                    const unsigned* src=static_cast<unsigned*>(pixels)+y*side;
                    for(int x=0;x<side;++x)row[x]=0x00ffffffu|(src[x]<<24);
                }
                page->Unlock(0);
            }
            else
            {
                page->Release();
                page=nullptr;
            }
        }
    }
    DeleteDC(dc);
    if(face)DeleteObject(face);
    if(bitmap)DeleteObject(bitmap);
    if(!page)return;

    tTexture** textures=new tTexture*[font->numTextures+1];
    for(unsigned i=0;i<font->numTextures;++i)textures[i]=font->textures[i];
    textures[font->numTextures]=page;
    delete[] font->textures;
    font->textures=textures;

    // Merge in codepoint order for FindGlyph's binary search.
    const unsigned total=font->numGlyphs+count;
    tTextureGlyph* glyphs=new tTextureGlyph[total];
    unsigned short* codes=new unsigned short[total];
    unsigned old=0;
    int i=0;
    const float scale=font->fontHeight/(cellHeight-2);
    for(unsigned n=0;n<total;++n)
    {
        tTextureGlyph& g=glyphs[n];
        if(i==count || (old<font->numGlyphs && font->mGlyphCodes[old]<letters[i]))
            g=font->glyphs[old++];
        else
        {
            const float u=(i%8)*64+1, y=(i/8)*cellHeight+1;
            g.code=letters[i];
            g.textureNum=font->numTextures;
            g.bottomLeft=rmt::Vector2(u/side,1-(y+cellHeight-2)/side);
            g.topRight=rmt::Vector2((u+widths[i])/side,1-y/side);
            g.leftBearing=g.rightBearing=0;
            g.advance=g.width=widths[i]*scale;
            ++i;
        }
        codes[n]=g.code;
    }
    delete[] font->glyphs;
    delete[] font->mGlyphCodes;
    font->glyphs=glyphs;
    font->mGlyphCodes=codes;
    font->numGlyphs=total;
    ++font->numTextures;
}
#endif

