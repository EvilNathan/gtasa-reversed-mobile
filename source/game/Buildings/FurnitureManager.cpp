// FurnitureManager_c — see FurnitureManager.h. Bodies from the
// arm64 disassembly of the locked target build, 0x52AAF0..
// 0x52ADE4 + 0x561EDC..0x56275C (Init/LoadFurniture/GetGroupId/
// GetSubGroupId live in the InteriorInit overlay). Status:
// reversed, NOT yet verified on device. Claims TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI. Parameter names of the
// external Group/SubGroup methods are INFERENSI from the
// Furniture_c fields they fill.
//
// Quirks kept as-is (TERAMATI): only C2/D2 ctor/dtor symbols;
// GetFurniture/GetRandomId/LoadFurniture index m_groups[group]
// with no bounds check (group -1 before any GROUP: line reads
// before the object); Exit only RemoveAll()s every list —
// subgroups/furniture are leaked, never deleted; Init zeroes
// the two curr-id globals, prepends all 512 entities to the
// pool (so the pool head is entity 511), inits the 9 groups,
// loads the data file and always returns 1; LoadFurniture
// adds an ITEM to *every* subgroup whose id matches (no
// break), formats "Cannot find model %s" into a buffer nobody
// reads when the model is unknown, and closes the file even
// when the first LoadLine already returned nullptr;
// GetGroupId maps IT_MISC to 8 (groups 5..7 have no name) and
// unknown names to -1; GetSubGroupId ids restart at 0 for
// each group prefix, unknown names return -1.

#include "FurnitureManager.h"

#include <cstdio>
#include <cstring>
#include <new>
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
uint16 g_currSubGroupId asm("g_currSubGroupId");   // 0xC28978 .bss
uint16 g_currFurnitureId asm("g_currFurnitureId"); // 0xC2A580 .bss

// ---- external declarations (original mangled names) ----
// Classes owned by other batches; only what this TU calls.
uint64 CFileMgr_OpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
void CFileMgr_CloseFile(uint64 file)
    asm("_ZN8CFileMgr9CloseFileEy");
char* CFileLoader_LoadLine(uint64 file)
    asm("_ZN11CFileLoader8LoadLineEy");
void* CModelInfo_GetModelInfo(const char* name, int32* index)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");

// ---- ctor/dtor: C2/D2 only, as in the binary ----

__attribute__((used)) void Construct(FurnitureManager_c* self)
    asm("_ZN18FurnitureManager_cC2Ev");
void Construct(FurnitureManager_c* self) {
    for (auto& group : self->m_groups)
        new (&group) FurnitureGroup_c();
    for (auto& entity : self->m_furnitureEntities)
        new (static_cast<ListItem_c*>(&entity)) ListItem_c();
    new (&self->m_furnitureEntityPool) List_c();
}

__attribute__((used)) void Destruct(FurnitureManager_c* self)
    asm("_ZN18FurnitureManager_cD2Ev");
void Destruct(FurnitureManager_c* self) {
    self->m_furnitureEntityPool.~List_c();
    for (int32 i = 511; i >= 0; --i)
        static_cast<ListItem_c*>(&self->m_furnitureEntities[i])
            ->~ListItem_c();
    for (int32 i = 8; i >= 0; --i)
        self->m_groups[i].~FurnitureGroup_c();
}

// ---- lifecycle ----

int32 FurnitureManager_c::Init() { // 0x561EDC
    g_currSubGroupId = 0;
    g_currFurnitureId = 0;
    for (auto& entity : m_furnitureEntities)
        m_furnitureEntityPool.AddItem(&entity);
    for (auto& group : m_groups)
        group.Init();
    LoadFurniture();
    return 1;
}

void FurnitureManager_c::Exit() { // 0x52AAF0
    m_furnitureEntityPool.RemoveAll();
    for (auto& group : m_groups) {
        // FurnitureGroup_c::Exit inlined (TERAMATI): clear each
        // subgroup's furniture list, then the subgroup list.
        for (auto* item = group.m_subGroupList.m_head; item;
             item = item->m_next)
            static_cast<FurnitureSubGroup_c*>(item)
                ->m_furnitureList.RemoveAll();
        group.m_subGroupList.RemoveAll();
    }
}

// ---- lookup ----
// Both walk the group's subgroup list themselves (the Group
// methods are inlined away here, TERAMATI) and tail-call the
// matching subgroup; no group bounds check.

Furniture_c* FurnitureManager_c::GetFurniture( // 0x52AC58
    int32 group, int32 subGroup, int16 id, uint8 rating) {
    for (auto* item = m_groups[group].m_subGroupList.m_head;
         item; item = item->m_next) {
        auto* sub = static_cast<FurnitureSubGroup_c*>(item);
        if (sub->m_id == subGroup)
            return sub->GetFurniture(id, rating);
    }
    return nullptr;
}

int32 FurnitureManager_c::GetRandomId( // 0x52AC90
    int32 group, int32 subGroup, uint8 rating) {
    for (auto* item = m_groups[group].m_subGroupList.m_head;
         item; item = item->m_next) {
        auto* sub = static_cast<FurnitureSubGroup_c*>(item);
        if (sub->m_id == subGroup)
            return sub->GetRandomId(rating);
    }
    return -1;
}

// ---- data file ----

void FurnitureManager_c::LoadFurniture() { // 0x561F94
    // Buffer sizes INFERENSI from the stack layout (token 0x20,
    // model 0x40, name 0x80); the sscanf formats are TERAMATI
    // .rodata strings.
    char token[32];
    char model[64];
    char name[128];
    int32 groupId = -1;
    int32 subGroupId = -1;

    uint64 file =
        CFileMgr_OpenFile("data\\furnitur.dat", "rb");
    for (char* line = CFileLoader_LoadLine(file); line;
         line = CFileLoader_LoadLine(file)) {
        if (line[0] == '#' || line[0] == '\0')
            continue;
        std::sscanf(line, "%s", token);
        if (std::strcmp(token, "GROUP:") == 0) {
            std::sscanf(line, "%s %s", token, name);
            groupId = GetGroupId(name);
        } else if (std::strcmp(token, "SUBGROUP:") == 0) {
            int32 v[7];
            std::sscanf(line, "%s %s %d %d %d %d %d %d %d",
                        token, name, &v[0], &v[1], &v[2], &v[3],
                        &v[4], &v[5], &v[6]);
            subGroupId = GetSubGroupId(name);
            // Argument shuffle TERAMATI: the three bool8
            // params take file values 6, 7, 5 (1-based among
            // the seven ints), in that order.
            m_groups[groupId].AddSubGroup(
                subGroupId, v[0], v[1], v[2], v[3],
                static_cast<uint8>(v[5]),
                static_cast<uint8>(v[6]),
                static_cast<uint8>(v[4]));
        } else if (std::strcmp(token, "ITEM:") == 0) {
            int32 a, b, c, d;
            std::sscanf(line, "%s %s %d %d %d %d", token, model,
                        &a, &b, &c, &d);
            int32 modelIndex;
            if (!CModelInfo_GetModelInfo(model, &modelIndex)) {
                std::sprintf(name, "Cannot find model %s",
                             model); // never read (quirk)
                continue;
            }
            for (auto* item =
                     m_groups[groupId].m_subGroupList.m_head;
                 item; item = item->m_next) {
                auto* sub =
                    static_cast<FurnitureSubGroup_c*>(item);
                if (sub->m_id == subGroupId)
                    sub->AddFurniture(
                        static_cast<uint16>(modelIndex),
                        static_cast<int16>(a),
                        static_cast<uint8>(b),
                        static_cast<uint8>(c),
                        static_cast<uint8>(d));
                // no break: every matching subgroup gets it
            }
        }
    }
    CFileMgr_CloseFile(file);
}

int32 FurnitureManager_c::GetGroupId(char* name) { // 0x562214
    // strcmp chain in the original; table preserves the exact
    // mapping including IT_MISC == 8 and unknown == -1.
    static const struct {
        const char* name;
        int32 id;
    } kGroups[] = {
        {"IT_SHOP", 0},    {"IT_OFFICE", 1},
        {"IT_LOUNGE", 2},  {"IT_BEDROOM", 3},
        {"IT_KITCHEN", 4}, {"IT_MISC", 8},
    };
    for (auto& group : kGroups)
        if (std::strcmp(name, group.name) == 0)
            return group.id;
    return -1;
}

int32 FurnitureManager_c::GetSubGroupId(char* name) { // 0x5622D0
    // 51 names, ids restart per group prefix (TERAMATI chain
    // order); unknown == -1.
    static const char* const kNames[] = {
        "SHOP_UNIT1_L",     "SHOP_UNIT1_R",
        "SHOP_UNIT1_M",     "SHOP_UNIT2_L",
        "SHOP_UNIT2_R",     "SHOP_UNIT2_M",
        "SHOP_UNIT3_L",     "SHOP_UNIT3_R",
        "SHOP_UNIT3_M",     "SHOP_UNIT4_L",
        "SHOP_UNIT4_R",     "SHOP_UNIT4_M",
        "SHOP_CHECKOUTS",   "SHOP_BASKETS",
        "SHOP_LIGHTS",      // 0..14
        "OFFICE_DESKS",     "OFFICE_CHAIRS",
        "OFFICE_WATERCOOLERS", "OFFICE_FILINGCABS", // 0..3
        "LOUNGE_SOFAS",     "LOUNGE_CHAIRS",
        "LOUNGE_TVSTANDS",  "LOUNGE_TVS",
        "LOUNGE_TABLES",    "LOUNGE_LAMPS",
        "LOUNGE_HIFI_TABLES", "LOUNGE_VIDEOS",
        "LOUNGE_HIFIS",     "LOUNGE_CONSOLES", // 0..9
        "BEDROOM_BEDS",     "BEDROOM_TABLES",
        "BEDROOM_DRAWERS",  "BEDROOM_WARDROBES", // 0..3
        "KITCHEN_UNIT_L",   "KITCHEN_UNIT_M",
        "KITCHEN_UNIT_R",   "KITCHEN_UNIT_SINKS",
        "KITCHEN_UNIT_FRIDGES", "KITCHEN_UNIT_OVENS",
        "KITCHEN_UNIT_WASHERS", "KITCHEN_UNIT_CORNERS",
        "KITCHEN_MICROWAVES", "KITCHEN_TOASTERS",
        "KITCHEN_TVS",      // 0..10
        "MISC_PLANTS",      "MISC_LIGHTS",
        "MISC_RUGS",        "MISC_PLATES",
        "MISC_FOOD",        "MISC_MAGAZINES",
        "MISC_CLOTHES",     // 0..6
    };
    static const int32 kFirstIndex[] = {0, 15, 19, 29, 33, 44,
                                        51};
    for (int32 g = 0; g < 6; ++g)
        for (int32 i = kFirstIndex[g]; i < kFirstIndex[g + 1];
             ++i)
            if (std::strcmp(name, kNames[i]) == 0)
                return i - kFirstIndex[g];
    return -1;
}
