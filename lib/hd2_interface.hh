#ifndef HD2_INTERFACE_HH
#define HD2_INTERFACE_HH

#include "hd1_interface.hh"

/** Implements the serial programming protocol of the Ailunce HD2.
 *
 * The HD2 speaks the HD1's protocol (see @c HD1Interface: frames, 120000 baud through the CH340
 * cable, timestamp frame and preamble before a write, @c END), with these differences, all
 * taken from captures of the manufacturer's software (HD2 CPS V1.14):
 *
 * - **Session start.** The ASCII command @c SLC7000 (reply @c BJDR380) puts the radio into
 *   programming mode. Without it, the radio answers frames but reboots by itself part-way
 *   through a full read. It only works as the first message after boot: once the radio has
 *   answered a frame, @c SLC7000 makes it deaf until it reboots. So every session starts with
 *   @c END (a reboot, which also wakes a deaf radio), a pause for the boot, then @c SLC7000.
 *   Before a read, the software also asks for the firmware with @c GetVer. Never send
 *   @c SLC7001 (the HD1's ident): it makes the HD2 deaf at any time.
 * - **Read tag.** The tag byte (b5) of a read request is a checksum-like value of the address;
 *   the radio does not answer an info request (@c 0x0d) without the right one. See
 *   @c readTag().
 * - **Band limits.** A codeplug write ends with a write of the 16-byte info block (command
 *   @c 0x0e, b4 @c 0x64, b5 @c 0x60), acknowledged like a @c 0x0f write.
 * - **Address book.** The "Write Contacts" session starts with @c SLC7000 and two 10-byte
 *   frames without end byte (@c 68 31 07 01 00 31 00 00 00 00, echoed, and
 *   @c 68 31 07 02 00 31 00 00 00 00, answered with direction 08).
 *
 * @ingroup hd2 */
class HD2Interface: public HD1Interface
{
  Q_OBJECT

public:
  /** Opens the port of the given descriptor at 120000 baud. */
  explicit HD2Interface(const USBDeviceDescriptor &descr, const ErrorStack &err=ErrorStack(),
                        QObject *parent=nullptr);

  /** Starts a session and checks the firmware (@c GetVer) and the model. */
  RadioInfo identifier(const ErrorStack &err=ErrorStack()) override;

  bool read_start(uint32_t bank, uint32_t addr, const ErrorStack &err=ErrorStack()) override;
  bool write(uint32_t bank, uint32_t addr, uint8_t *data, int nbytes, const ErrorStack &err=ErrorStack()) override;

  /** Starts a session: @c END (unless the radio was just rebooted), wait for the boot,
   * @c SLC7000. */
  bool waitReady(const ErrorStack &err=ErrorStack()) override;
  /** Ends the session with @c END; the radio reboots. */
  bool reboot(const ErrorStack &err=ErrorStack()) override;
  /** A fresh session and the two start frames of "Write Contacts". */
  bool startAddressBookWrite(const ErrorStack &err=ErrorStack()) override;

  /** The firmware string of the last @c GetVer, e.g. "HD-GPS-HD2PA-C7000-V2.1.3-GPS.bin". */
  const QString &firmware() const;

  /** The tag (b5) of a read request as the manufacturer's software sends it: for @c 0x31 (page
   * address @c a) <tt>0xff − (0x15 + ⌊(a − 0x88)/256⌋)</tt>, otherwise
   * <tt>0xff − (0x10 + (a >> 8) + (((a & 0xff) + len − 1) >> 7))</tt>, both modulo 256. */
  static uint8_t tag(uint8_t cmd, uint16_t addr, uint16_t len);

protected:
  /** See @c tag(). */
  uint8_t readTag(uint8_t cmd, uint16_t addr, uint16_t len) const override;
  /** Progress byte of the next frame of a codeplug write, as the manufacturer's software sends. */
  uint8_t codeplugProgress() const override;
  /** @c GetVer: reads the firmware string. Only right after @c SLC7000. */
  bool readFirmware(const ErrorStack &err);

protected:
  /** The firmware string. */
  QString _firmware;
  /** Whether @c END was sent since the radio last answered. */
  bool _rebooted;
};

#endif // HD2_INTERFACE_HH
