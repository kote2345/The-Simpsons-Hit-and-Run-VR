#include <modstream.h>
#include <modlist.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Check failed: %s\n", #x); std::exit(1); } } while (0)

static std::string readMod(const char* name)
{
    SharModFile file{};
    const char* target = nullptr;
    CHECK(shar_ModResolve(name, &file, &target) == SHAR_MOD_FILE);
    CHECK(shar_ModConsume(name, &file));
    CHECK(!shar_ModConsume(name, &file));
    ModStream stream(file);
    CHECK(stream.Seek(0, SEEK_SET) == 0);
    std::string data(file.size, '\0');
    CHECK(stream.Read(data.data(), 1, data.size() + 1) == data.size());
    CHECK(stream.Seek(1, SEEK_END) == -1);
    CHECK(stream.Seek(-1, SEEK_END) == file.size - 1);
    char last = 0;
    CHECK(stream.Read(&last, 1, 1) == 1 && last == data.back());
    return data;
}

int main(int argc, char**)
{
    SharModFile file{};
    const char* target = nullptr;
    CHECK(shar_ModResolve("unknown", &file, &target) == SHAR_MOD_NONE);
    if (argc > 1)
    {
        CHECK(!shar_ModsLoaded() && !shar_ModSaveDir());
        return 0;
    }
    CHECK(shar_ModsLoaded());
    ModList draft;
    CHECK(draft.Scan() && draft.rows.size()==4);
    CHECK(draft.rows[1].name=="A.lmlm" && draft.rows[1].enabled);
    CHECK(draft.rows[3].name=="Library v2" && !draft.rows[3].enabled);
    CHECK(!draft.Move(0,-1) && !draft.Move(3,1));
    draft.rows[0].enabled=false;
    draft.rows[3].enabled=true;
    CHECK(draft.Move(3,-1) && draft.Save());
    CHECK(draft.Scan() && draft.rows[0].name=="A.lmlm" && draft.rows[1].name=="Library v2");
    draft.rows[0].name="../invalid";
    CHECK(!draft.Save() && draft.Scan() && draft.rows[0].name=="A.lmlm");
    for(auto& row:draft.rows) row.enabled=false;
    CHECK(draft.Save() && draft.Scan());
    for(auto& row:draft.rows) CHECK(!row.enabled);
    CHECK(readMod("C:\\ART\\a.p3d") == "HELLO");
    CHECK(readMod("alias") == "HELLO");
    CHECK(readMod("art/b") == "loose");
    CHECK(shar_ModResolve("hide", &file, &target) == SHAR_MOD_MISSING);
    CHECK(shar_ModOccluded("HIDE") && !shar_ModOccluded("alias"));
    CHECK(shar_ModResolve("original", &file, &target) == SHAR_MOD_REDIRECT);
    CHECK(shar_ModAdditionalFile("art\\A.p3d", 0) && !shar_ModAdditionalFile("art\\A.p3d", 1));
    CHECK(shar_ModHackRequired("NoCheats"));
    CHECK(shar_ModLimit("Cars", "SkidMarkLimit", 1) == 101);
    CHECK(std::string(shar_ModSaveDir()) == "ModSaves/Test");
    CHECK(readMod("scripts/test.mfk") == std::string("HELLO:7\0!RCFEnglish", 19));
    shar_ModSetGameLanguage("French");
    CHECK(readMod("scripts/test.mfk") == std::string("HELLO:7\0!RCFFrench", 18));
}
