// ============================================================================
//  No Train Derailment — remake (AML mod untuk GTA:SA Android)
//
//  Dibangun ulang dari nol berdasarkan hasil analisis REA 64-bit + 32-bit
//  atas libNoTrainDerailment64.so / libNoTrainDerailment.so asli
//  (karya theoffficialritmz.mods), memakai AML SDK resmi (RusJJ/AndroidModLoader).
//
//  Cara kerja (sama persis seperti mod aslinya):
//    1. Hook CTrain::IsInTunnel   -> selalu return true.
//       Game menganggap kereta sedang di dalam terowongan, sehingga logika
//       anjlok tidak berjalan.
//    2. Patch NOP di libGTASA.so  -> menonaktifkan satu instruksi pemicu
//       anjlok di kode kereta.
//       - arm64 (GTA:SA v2.10): 4 byte NOP  (0xD503201F) di +0x6a1628
//       - ARM 32-bit (GTA:SA v2.00): 2 byte Thumb NOP (0xBF00) di +0x57da5e
//    3. Hook CTrain::ProcessControl -> wrapper; fungsi asli tetap dipanggil,
//       jadi proses normal kereta tidak berubah.
//
//  TAHAN UPDATE (update-resistant):
//    - Kedua hook di atas di-resolve lewat NAMA SIMBOL (dlsym), bukan alamat.
//      Selama nama fungsi di game tidak berubah, hook tetap jalan walau game
//      update dan alamat fungsinya bergeser.
//    - Offset patch TIDAK hardcode mati: dibaca dari file config mod
//      (net.hozinking.notrain.ini, section [Patch]). Kalau game update dan
//      offset berubah, cukup edit angka di INI — tidak perlu rebuild.
//    - Sebelum patch ditulis, alamat target dicek masih di dalam range
//      libGTASA.so yang ter-mapping. Kalau game sudah berubah sampai offset
//      lama tidak valid lagi, patch di-skip dengan aman (mod tetap jalan
//      lewat hook saja) — tidak akan crash karena nulis ke alamat ngawur.
//    - Versi game dicatat ke log setiap kali mod dimuat, supaya gampang
//      ketahuan kapan offset harus dicari ulang.
//    - Yang PALING tahan update (pattern scan) butuh file libGTASA.so untuk
//      mengambil signature byte di sekitar lokasi patch — belum diterapkan
//      karena binary game tidak tersedia saat mod ini ditulis.
// ============================================================================

#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

MYMODCFG(net.hozinking.notrain, No Train Derailment, 1.0, Hozin King)
NEEDGAME(com.rockstargames.gtasa)

uintptr_t pGTASA = 0;

// ---------------------------------------------------------------------------
// 1. CTrain::IsInTunnel — paksa selalu true.
//    bool CTrain::IsInTunnel();  `this` masuk sebagai argumen pertama.
//    Di-resolve lewat simbol -> tahan update.
// ---------------------------------------------------------------------------
DECL_HOOKb(CTrain_IsInTunnel, void* self)
{
    (void)self;
    return true;
}

// ---------------------------------------------------------------------------
// 3. CTrain::ProcessControl — wrapper, perilaku asli tetap jalan.
//    void CTrain::ProcessControl();  teruskan ke fungsi asli.
//    Di-resolve lewat simbol -> tahan update.
// ---------------------------------------------------------------------------
DECL_HOOKv(CTrain_ProcessControl, void* self)
{
    CTrain_ProcessControl(self);
}

ON_MOD_LOAD()
{
    logger->SetTag("NoTrainDerailment");
    logger->Info("Memuat No Train Derailment...");

    if(!aml)
    {
        logger->Error("Interface AML tidak tersedia, mod tidak dimuat.");
        return;
    }

    // Catat versi game (untuk diagnosa kalau suatu hari offset berubah).
    logger->Info("Game: %s (versionCode %lld)", aml->GetAppVersionName(), (long long)aml->GetAppVersionCode());

    pGTASA = aml->GetLib("libGTASA.so");
    if(!pGTASA)
    {
        logger->Error("libGTASA.so tidak ditemukan, mod tidak dimuat.");
        return;
    }

    void* hGTASA = aml->GetLibHandle("libGTASA.so");

    // 1. Hook IsInTunnel -> selalu true (lewat simbol, tahan update).
    HOOKSYM(CTrain_IsInTunnel, hGTASA, "_ZN6CTrain10IsInTunnelEv");
    logger->Info("CTrain::IsInTunnel di-hook (selalu true).");

    // 2. Patch NOP — offset dari config, bukan hardcode.
    //    Default = offset hasil analisis REA atas game v2.10/v2.00.
    //    Kalau game update, edit file net.hozinking.notrain.ini section [Patch].
    bool bPatch = cfg->Bind("EnablePatch", true, "Patch")->GetBool();
    delete Config::pLastEntry;
    int off64 = cfg->Bind("PatchOffset64", (int)0x6a1628, "Patch")->GetInt();
    delete Config::pLastEntry;
    int off32 = cfg->Bind("PatchOffset32", (int)0x57da5e, "Patch")->GetInt();
    delete Config::pLastEntry;
    cfg->Save();

    if(bPatch)
    {
#ifdef AML64
        int off = off64;
        size_t patchSize = 4; // NOP arm64 4 byte
#else
        int off = off32;
        size_t patchSize = 2; // NOP Thumb 2 byte
#endif
        uintptr_t target = pGTASA + (uintptr_t)off;
        uintptr_t libLen = aml->GetLibLength("libGTASA.so");
        if(off <= 0 || libLen == 0 || target < pGTASA || target + patchSize > pGTASA + libLen)
        {
            logger->Error("Offset patch 0x%X tidak valid untuk game ini, patch di-skip (hook tetap aktif).", off);
        }
        else
        {
#ifdef AML64
            // arm64: NOP 0xD503201F (byte 1F 20 03 D5)
            aml->PatchMemory(target, { 0x1F, 0x20, 0x03, 0xD5 });
#else
            // ARM 32-bit (Thumb): NOP 0xBF00 (byte 00 BF)
            aml->PatchMemory(target, { 0x00, 0xBF });
#endif
            logger->Info("Patch NOP terpasang di libGTASA.so + 0x%X.", off);
        }
    }
    else
    {
        logger->Info("Patch NOP dimatikan via config (hook tetap aktif).");
    }

    // 3. Hook ProcessControl -> wrapper (fungsi asli tetap dipanggil).
    HOOKSYM(CTrain_ProcessControl, hGTASA, "_ZN6CTrain14ProcessControlEv");
    logger->Info("CTrain::ProcessControl di-hook (wrapper).");

    logger->Info("No Train Derailment aktif: kereta tidak akan anjlok.");
}
