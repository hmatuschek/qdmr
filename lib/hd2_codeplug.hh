#ifndef HD2_CODEPLUG_HH
#define HD2_CODEPLUG_HH

#include "hd1_codeplug.hh"

/** Represents the binary codeplug of the Ailunce HD2.
 *
 * The HD2's codeplug is the HD1's (see @c HD1Codeplug), with these differences:
 * - The byte space continues to @c 0x5b7f in one region (settings, keys, radio IDs, the DTMF
 *   form at @c 0x4400, encryption keys); the HD1 has gaps there.
 * - The @c 0x31 space adds page @c 0x1e03 to the messages and the pages @c 0x4000 and
 *   @c 0x4280–0x4282, which this class does not decode.
 * - A channel name has 12 characters. The two bytes after it hold HD2-only analog fields
 *   (optional signals, PTT ID, "RX all private call"); they are kept, and a new channel gets 0.
 * - 256 zones instead of 250.
 * - A write ends with the info block (band limits), as the manufacturer's software does.
 *
 * @section hd2cpl Memory layout (differences)
 * <table>
 *  <tr><th>Bank</th><th>Address</th><th>Size</th><th>Content</th></tr>
 *  <tr><td>0x0f</td><td>0x2900</td><td>0x3280</td><td>Settings to encryption keys, one region</td></tr>
 *  <tr><td>0x31</td><td>0x2200 × 0x400</td><td>256 × 0x91</td><td>Zones</td></tr>
 *  <tr><td>0x31</td><td>0x4000, 0x4280 × 0x400</td><td>1 + 3 pages</td><td>Not decoded</td></tr>
 * </table>
 *
 * @ingroup hd2 */
class HD2Codeplug : public HD1Codeplug
{
  Q_OBJECT

public:
  /** The memory regions of the HD2. */
  struct Regions {
    /** The allocated, non-overlapping elements. */
    static QList<Region> elements();
    /** The regions a codeplug read covers, in the order of the manufacturer's software. */
    static QList<Region> reads();
    /** The regions a codeplug write covers, in order; the info block last. */
    static QList<Region> writes();
  };

  /** Some limits. */
  struct Limit {
    static constexpr unsigned int zones() { return 256; }              ///< Zones.
    static constexpr unsigned int channelNameLength() { return 12; }   ///< Channel name length.
  };

public:
  /** Empty codeplug with all regions allocated. */
  explicit HD2Codeplug(QObject *parent=nullptr);

  /** Number of write frames of @c regions (bulk 4 KiB, byte space 128 bytes, info 16). */
  static unsigned int frameCount(const QList<Region> &regions);

  QList<Region> readRegions() const override;
  QList<Region> writeRegions() const override;
  unsigned int zoneCount() const override;
  unsigned int channelNameLength() const override;
};

#endif // HD2_CODEPLUG_HH
