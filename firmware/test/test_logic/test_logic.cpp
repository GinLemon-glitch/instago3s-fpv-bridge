// Test sul computer della logica che non dipende dall'hardware:
// lettura dei messaggi MSP dall'FC e tasto di scatto sulla radio.
//   cd firmware && pio test -e native
#include <unity.h>

#include "fc/FCInterface.h"
#include "bridge/CameraBridge.h"

unsigned long g_fakeMillis = 1000;
FakeSerial Serial;
FakeSerial Serial1;

static FCInterface *fc;

// Risposta MSP v1 dall'FC: $ M > size cmd payload checksum
static void fcReply(uint8_t cmd, const std::vector<uint8_t> &payload, bool goodCrc = true)
{
    uint8_t crc = (uint8_t)payload.size() ^ cmd;
    for (uint8_t b : payload) crc ^= b;
    if (!goodCrc) crc ^= 0xFF;

    std::vector<uint8_t> frame = {'$', 'M', '>', (uint8_t)payload.size(), cmd};
    frame.insert(frame.end(), payload.begin(), payload.end());
    frame.push_back(crc);
    for (uint8_t b : frame) Serial1.rx.push_back(b);

    fc->update();
}

// MSP_STATUS con il bit 0 dei flight mode (= ARM, vedi BOXIDS) acceso o spento
static void status(bool armed)
{
    fcReply(101, {0, 0, 0, 0, 0, 0, (uint8_t)(armed ? 1 : 0), 0, 0, 0, 0});
}

// MSP_RC con CH10 al valore indicato e gli altri a 1500
static void rcCh10(uint16_t value)
{
    std::vector<uint8_t> p;
    for (int ch = 0; ch < 16; ch++)
    {
        uint16_t v = (ch == 9) ? value : 1500;
        p.push_back(v & 0xFF);
        p.push_back(v >> 8);
    }
    fcReply(105, p);
}

void setUp()
{
    g_fakeMillis = 1000;
    Serial1.rx.clear();
    Serial1.tx.clear();
    static FCInterface instance;
    instance = FCInterface();
    fc = &instance;
    fc->begin();
}

void tearDown() {}

void test_arm_letto_da_status_dopo_boxids()
{
    fcReply(119, {0, 1, 2});      // BOXIDS: ARM al bit 0
    status(false);
    TEST_ASSERT_TRUE(fc->isLinkUp());
    TEST_ASSERT_TRUE(fc->isArmKnown());
    TEST_ASSERT_FALSE(fc->isArmed());

    status(true);
    TEST_ASSERT_TRUE(fc->isArmed());
}

void test_checksum_sbagliato_scartato_e_contato()
{
    fcReply(119, {0});
    fcReply(101, {0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0}, false);
    TEST_ASSERT_FALSE(fc->isArmed());
    TEST_ASSERT_EQUAL_UINT32(1, fc->getCrcErrors());
}

void test_link_perso_vuol_dire_non_armato()
{
    fcReply(119, {0});
    status(true);
    TEST_ASSERT_TRUE(fc->isArmed());

    g_fakeMillis += 2000;         // nessuna risposta per 2 s
    fc->update();
    TEST_ASSERT_FALSE(fc->isLinkUp());
    TEST_ASSERT_FALSE(fc->isArmed());
    TEST_ASSERT_FALSE(fc->isArmKnown());
}

void test_canali_rc()
{
    rcCh10(2000);
    TEST_ASSERT_TRUE(fc->isRcValid());
    TEST_ASSERT_EQUAL_UINT16(2000, fc->getRcChannel(9));
    TEST_ASSERT_EQUAL_UINT16(1500, fc->getRcChannel(0));
}

void test_messaggio_osd_rifiutato_senza_fc()
{
    TEST_ASSERT_FALSE(fc->setOsdMessage(0, "REC"));
    status(false);
    TEST_ASSERT_TRUE(fc->setOsdMessage(0, "REC"));
}

void test_tasto_radio_un_solo_scatto_per_pressione()
{
    CameraBridge bridge;
    bridge.begin(*fc);

    rcCh10(1000); bridge.update();
    TEST_ASSERT_FALSE(bridge.isShutterEvent());   // posizione iniziale: nessuno scatto

    rcCh10(2000); bridge.update();
    TEST_ASSERT_TRUE(bridge.isShutterEvent());    // pressione
    TEST_ASSERT_FALSE(bridge.isShutterEvent());   // letto una volta sola

    rcCh10(2000); bridge.update();
    TEST_ASSERT_FALSE(bridge.isShutterEvent());   // tenuto premuto

    rcCh10(1000); bridge.update();
    TEST_ASSERT_FALSE(bridge.isShutterEvent());   // rilascio

    rcCh10(2000); bridge.update();
    TEST_ASSERT_TRUE(bridge.isShutterEvent());    // seconda pressione
}

void test_tasto_premuto_al_ritorno_del_link_non_scatta()
{
    CameraBridge bridge;
    bridge.begin(*fc);

    rcCh10(1000); bridge.update();
    g_fakeMillis += 2000; fc->update(); bridge.update();   // link perso

    rcCh10(2000); bridge.update();                         // torna con tasto premuto
    TEST_ASSERT_FALSE(bridge.isShutterEvent());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_arm_letto_da_status_dopo_boxids);
    RUN_TEST(test_checksum_sbagliato_scartato_e_contato);
    RUN_TEST(test_link_perso_vuol_dire_non_armato);
    RUN_TEST(test_canali_rc);
    RUN_TEST(test_messaggio_osd_rifiutato_senza_fc);
    RUN_TEST(test_tasto_radio_un_solo_scatto_per_pressione);
    RUN_TEST(test_tasto_premuto_al_ritorno_del_link_non_scatta);
    return UNITY_END();
}
