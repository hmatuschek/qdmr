#include "hd2_test.hh"
#include "config.hh"
#include "hd2_codeplug.hh"
#include "hd2_callsigndb.hh"
#include "hd2_interface.hh"
#include "errorstack.hh"
#include "zone.hh"
#include "configcopyvisitor.hh"
#include "userdatabase.hh"
#include <QTemporaryFile>
#include <QTest>


HD2Test::HD2Test(QObject *parent)
  : UnitTestBase(parent)
{
}

void
HD2Test::testBasicConfigEncoding() {
  ErrorStack err;
  HD2Codeplug codeplug;
  if (! codeplug.encode(&_basicConfig, Codeplug::Flags(), err))
    QFAIL(QString("Cannot encode codeplug for HD2: %1").arg(err.format()).toStdString().c_str());
}

void
HD2Test::testBasicConfigDecoding() {
  ErrorStack err;
  HD2Codeplug codeplug;
  if (! codeplug.encode(&_basicConfig, Codeplug::Flags(), err))
    QFAIL(QString("Cannot encode codeplug for HD2: %1").arg(err.format()).toStdString().c_str());
  Config config;
  if (! codeplug.decode(&config, err))
    QFAIL(QString("Cannot decode codeplug for HD2: %1").arg(err.format()).toStdString().c_str());
  QCOMPARE(config.channelList()->count(), _basicConfig.channelList()->count());
  QCOMPARE(config.zones()->count(), _basicConfig.zones()->count());
}

void
HD2Test::testBasicConfigReencoding() {
  ErrorStack err;
  HD2Codeplug codeplug;
  if (! codeplug.encode(&_basicConfig, Codeplug::Flags(), err))
    QFAIL(QString("Cannot encode codeplug for HD2: %1").arg(err.format()).toStdString().c_str());
  Config originalConfig;
  if (! codeplug.decode(&originalConfig, err))
    QFAIL(QString("Cannot decode codeplug for HD2: %1").arg(err.format()).toStdString().c_str());
  if (! codeplug.encode(&originalConfig, Codeplug::Flags(), err))
    QFAIL(QString("Cannot re-encode codeplug for HD2: %1").arg(err.format()).toStdString().c_str());
  Config testConfig;
  if (! codeplug.decode(&testConfig, err))
    QFAIL(QString("Cannot decode codeplug for HD2: %1").arg(err.format()).toStdString().c_str());
  if (0 != originalConfig.compare(testConfig)) {
    QString orig, test;
    QTextStream origStream(&orig), testStream(&test);
    originalConfig.toYAML(origStream);
    testConfig.toYAML(testStream);
    QFAIL(QString("Decoded config of HD2 does not match source:\n%1\n%2").arg(orig).arg(test)
          .toStdString().c_str());
  }
}

void
HD2Test::testRegions() {
  HD2Codeplug codeplug;
  // Reads: byte space in 128-byte requests, pages one by one (frameCount() counts 4 KiB
  // blocks, so count the pages here).
  unsigned int reads = 0;
  for (const HD1Codeplug::Region &r: codeplug.readRegions())
    reads += (HD1Interface::Bulk == r.bank) ? r.size/HD1Interface::pageSize() : (r.size + 127)/128;
  QCOMPARE(reads, 798U);
  QCOMPARE(HD2Codeplug::frameCount(codeplug.writeRegions()), 284U);
  QCOMPARE(codeplug.writeRegions().last().bank, HD1Interface::Info);
  // Every region read is allocated.
  for (const HD1Codeplug::Region &r: codeplug.readRegions())
    QVERIFY(nullptr != codeplug.bankData(r.bank, r.address + r.size - 1));
}

void
HD2Test::testReadTags() {
  // From a capture of the manufacturer's software.
  QCOMPARE(HD2Interface::tag(0x0d, 0x0000, 16), uint8_t(0xef));
  QCOMPARE(HD2Interface::tag(0x0f, 0xe800, 7), uint8_t(0x07));
  QCOMPARE(HD2Interface::tag(0x0f, 0x2950, 64), uint8_t(0xc5));
  QCOMPARE(HD2Interface::tag(0x0f, 0x0080, 128), uint8_t(0xee));
  QCOMPARE(HD2Interface::tag(0x0f, 0x5b00, 128), uint8_t(0x94));
  QCOMPARE(HD2Interface::tag(0x0f, 0xe000, 64), uint8_t(0x0f));
  QCOMPARE(HD2Interface::tag(0x31, 0x0000, 1024), uint8_t(0xeb));
  QCOMPARE(HD2Interface::tag(0x31, 0x1b84, 1024), uint8_t(0xd0));
  QCOMPARE(HD2Interface::tag(0x31, 0x1b88, 1024), uint8_t(0xcf));
  QCOMPARE(HD2Interface::tag(0x31, 0x21d8, 1024), uint8_t(0xc9));
  QCOMPARE(HD2Interface::tag(0x31, 0x4280, 1024), uint8_t(0xa9));
}

void
HD2Test::testChannelName() {
  ErrorStack err;
  HD2Codeplug codeplug;
  QVERIFY2(codeplug.encode(&_basicConfig, Codeplug::Flags(), err), err.format().toStdString().c_str());
  uint8_t *ch1 = codeplug.bankData(HD1Interface::Bulk, HD2Codeplug::Offset::channels());
  ch1[0x90] = 0x02;  // optional signal 2: row 3
  ch1[0x91] = 0x45;  // RX all private call, DTMF, PTT ID at start
  Config config;
  QVERIFY(codeplug.decode(&config, err));
  config.channelList()->channel(0)->setName("Fourteen chars");
  QVERIFY2(codeplug.encode(&config, Codeplug::Flags(), err), err.format().toStdString().c_str());
  QCOMPARE(QByteArray(reinterpret_cast<const char *>(ch1) + 0x84, 12), QByteArray("Fourteen cha"));
  QCOMPARE(ch1[0x90], uint8_t(0x02));
  QCOMPARE(ch1[0x91], uint8_t(0x45));
  Config decoded;
  QVERIFY(codeplug.decode(&decoded, err));
  QCOMPARE(decoded.channelList()->channel(0)->name(), QString("Fourteen cha"));
}

void
HD2Test::testZones() {
  ErrorStack err;
  QScopedPointer<Config> owned(ConfigCopy::copy(&_basicConfig, err)->as<Config>());
  QVERIFY(owned);
  Config &config = *owned;
  Channel *ch = config.channelList()->channel(0);
  while (config.zones()->count() < 256) {
    Zone *z = new Zone(QString("Z%1").arg(config.zones()->count()));
    z->A()->add(ch);
    config.zones()->add(z);
  }
  HD2Codeplug codeplug;
  QVERIFY2(codeplug.encode(&config, Codeplug::Flags(), err), err.format().toStdString().c_str());
  Config decoded;
  QVERIFY(codeplug.decode(&decoded, err));
  QCOMPARE(decoded.zones()->count(), 256);
  QCOMPARE(decoded.zones()->zone(255)->name(), QString("Z255"));

  Zone *z = new Zone("Z256");
  z->A()->add(ch);
  config.zones()->add(z);
  ErrorStack tooMany;
  QVERIFY(! codeplug.encode(&config, Codeplug::Flags(), tooMany));
}

void
HD2Test::testChannelBitmap() {
  ErrorStack err;
  HD2Codeplug codeplug;
  QVERIFY2(codeplug.encode(&_basicConfig, Codeplug::Flags(), err), err.format().toStdString().c_str());
  const uint8_t *bitmap = codeplug.bankData(HD1Interface::Small, HD2Codeplug::Offset::channelBitmap());
  unsigned int n = _basicConfig.channelList()->count();
  for (unsigned int i=0; i<3000; i++)
    QCOMPARE(bool(bitmap[i/8] & (1 << (i%8))), i >= n);
}

void
HD2Test::testAddressBook() {
  QTemporaryFile file;
  QVERIFY(file.open());
  file.write("{\"users\": [{\"id\": 2620010, \"callsign\": \"DL1ABC\", \"fname\": \"Name\", "
             "\"city\": \"City\", \"state\": \"State\", \"country\": \"Germany\"}]}");
  file.close();
  UserDatabase db(false);
  QVERIFY(db.load(file.fileName()));

  ErrorStack err;
  HD2CallsignDB book;
  QVERIFY2(book.encode(&db, CallsignDB::Flags(), err), err.format().toStdString().c_str());
  const DFUFile::Image &img = book.image(0);
  QCOMPARE(img.numElements(), 8);
  // The HD1's areas, then the HD2's in the order of the manufacturer's software.
  QCOMPARE(img.element(5).address(), HD2CallsignDB::Offset::blank3());
  QCOMPARE(img.element(6).address(), HD2CallsignDB::Offset::blank4());
  QCOMPARE(img.element(7).address(), HD2CallsignDB::Offset::blank5());
  for (int i=5; i<8; i++) {
    QCOMPARE(img.element(i).memSize() % 0x1000, 0U);
    QVERIFY(img.element(i).data() == QByteArray(img.element(i).memSize(), char(0xff)));
  }
  HD1CallsignDB::EntryElement el(book.data(0));
  QCOMPARE(el.number(), 2620010U);
}


QTEST_GUILESS_MAIN(HD2Test)
