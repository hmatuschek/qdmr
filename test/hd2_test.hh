#ifndef HD2TEST_HH
#define HD2TEST_HH

#include "libdmrconfigtest.hh"

class HD2Test : public UnitTestBase
{
  Q_OBJECT

public:
  explicit HD2Test(QObject *parent = nullptr);

private slots:
  void testBasicConfigEncoding();
  void testBasicConfigDecoding();
  void testBasicConfigReencoding();
  /** Read and write plans as the manufacturer's software: 798 reads, 283 writes + info. */
  void testRegions();
  /** Read tags (b5) as the manufacturer's software sends them. */
  void testReadTags();
  /** Names have 12 characters; the HD2-only bytes after them are kept. */
  void testChannelName();
  /** 256 zones fit, 257 do not. */
  void testZones();
  /** The channel usage bitmap follows the channel table. */
  void testChannelBitmap();
  /** The address book adds the HD2-only areas, as 0xff, in the software's order. */
  void testAddressBook();
};

#endif // HD2TEST_HH
