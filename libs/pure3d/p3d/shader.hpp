//=============================================================================
// Copyright (c) 2002 Radical Games Ltd.  All rights reserved.
//=============================================================================


#ifndef _SHADER_HPP_
#define _SHADER_HPP_

#include <p3d/entity.hpp>
#include <p3d/loadmanager.hpp>
#include <pddi/pddi.hpp>
#include <p3d/texture.hpp>

class pddiShader;

class tShader : public tEntity
{
public:
    tShader();
    tShader(const char* shaderName, char* definition = NULL);

    pddiShader* GetShader(void) const { return shader; }

    const char* GetType(void) const {return shader->GetType();} 

    void  SetTexture(unsigned paramName, tTexture* v) {shader->SetTexture(paramName, v ? v->GetTexture() : NULL);}
    void  SetInt(unsigned paramName, int v) {shader->SetInt(paramName, v);}
    void  SetFloat(unsigned paramName, float v) {shader->SetFloat(paramName, v);}
    void  SetColour(unsigned paramName, pddiColour v) {shader->SetColour(paramName, v);}
    void  SetVector(unsigned paramName, const pddiVector& v) {shader->SetVector(paramName, v);}
    void  SetMatrix(unsigned paramName, const pddiMatrix& v) {shader->SetMatrix(paramName, v);}

    bool mTranslucent;
#ifdef RAD_MOD_FILES
    // Linux port: the blend mode the shader file (or a mod's override) gives, -1 for none: characters force alpha on
    // every shader, mods' CustomCharacterSupport BlendModeSupport keeps additive and subtractive ones
    int mFileBlendMode = -1;
#endif
protected:
    ~tShader();
    pddiShader* shader;

};

class tShaderLoader : public tSimpleChunkHandler
{
public:
    tShaderLoader();
    tEntity* LoadObject(tChunkFile* file, tEntityStore* store);

protected:
    ~tShaderLoader() {}

};

class tShaderDefinitionLoader : public tChunkHandler
{
public:
    bool CheckChunkID(unsigned);
    tLoadStatus Load(tChunkFile* file, tEntityStore* store);

protected:
    ~tShaderDefinitionLoader() {}

};

#endif

