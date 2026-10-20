#include "hd2_interface.hh"
#include "logger.hh"
#include <QThread>

static constexpr uint8_t CMD_BANDS = 0x0e;

/* The progress byte (b4) of the 283 frames of a codeplug write, as the manufacturer's software
 * (HD2 CPS V1.14) sends it; taken from a serial capture. The info-block write after them has
 * its own (0x64). */
static const uint8_t writeProgress[] = {
  0x00, 0x01, 0x01, 0x01, 0x02, 0x02, 0x03, 0x03, 0x04, 0x04, 0x04, 0x05, 0x05, 0x06, 0x06, 0x07,
  0x07, 0x07, 0x08, 0x08, 0x09, 0x09, 0x0a, 0x0a, 0x0b, 0x0b, 0x0b, 0x0c, 0x0c, 0x0d, 0x0d, 0x0e,
  0x0e, 0x0e, 0x0f, 0x0f, 0x10, 0x10, 0x11, 0x11, 0x11, 0x12, 0x12, 0x13, 0x13, 0x14, 0x14, 0x14,
  0x15, 0x15, 0x16, 0x16, 0x17, 0x17, 0x17, 0x18, 0x18, 0x19, 0x19, 0x1a, 0x1a, 0x1a, 0x1b, 0x1b,
  0x1c, 0x1c, 0x1d, 0x1d, 0x1e, 0x1e, 0x1e, 0x1f, 0x1f, 0x20, 0x20, 0x21, 0x21, 0x21, 0x22, 0x22,
  0x23, 0x23, 0x24, 0x24, 0x24, 0x25, 0x25, 0x26, 0x26, 0x27, 0x27, 0x27, 0x28, 0x28, 0x29, 0x29,
  0x2a, 0x2a, 0x2a, 0x2b, 0x2b, 0x2c, 0x2c, 0x2d, 0x2d, 0x2d, 0x2e, 0x2e, 0x2f, 0x2f, 0x2f, 0x2f,
  0x2f, 0x30, 0x30, 0x30, 0x30, 0x31, 0x31, 0x31, 0x31, 0x31, 0x32, 0x32, 0x32, 0x32, 0x32, 0x33,
  0x33, 0x33, 0x33, 0x34, 0x34, 0x34, 0x34, 0x34, 0x35, 0x35, 0x35, 0x35, 0x35, 0x36, 0x36, 0x36,
  0x36, 0x37, 0x37, 0x37, 0x37, 0x37, 0x38, 0x38, 0x38, 0x38, 0x38, 0x39, 0x39, 0x39, 0x39, 0x3a,
  0x3a, 0x3a, 0x3a, 0x3a, 0x3b, 0x3b, 0x3b, 0x3b, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3d, 0x3d, 0x3d,
  0x3d, 0x3d, 0x3e, 0x3e, 0x3e, 0x3e, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x40, 0x40, 0x40, 0x40, 0x40,
  0x41, 0x41, 0x41, 0x41, 0x42, 0x42, 0x42, 0x42, 0x42, 0x43, 0x43, 0x43, 0x43, 0x43, 0x44, 0x44,
  0x44, 0x44, 0x45, 0x45, 0x45, 0x45, 0x45, 0x46, 0x46, 0x46, 0x46, 0x47, 0x47, 0x47, 0x47, 0x47,
  0x48, 0x48, 0x48, 0x48, 0x48, 0x49, 0x49, 0x49, 0x49, 0x4a, 0x4a, 0x4a, 0x4a, 0x4a, 0x4b, 0x4b,
  0x4b, 0x4b, 0x4b, 0x4c, 0x4c, 0x4c, 0x4c, 0x4d, 0x4d, 0x4d, 0x4d, 0x4d, 0x4e, 0x4e, 0x4e, 0x4e,
  0x4f, 0x4f, 0x4f, 0x4f, 0x4f, 0x50, 0x50, 0x50, 0x50, 0x50, 0x51, 0x51, 0x51, 0x51, 0x52, 0x52,
  0x52, 0x52, 0x52, 0x53, 0x53, 0x53, 0x53, 0x53, 0x54, 0x54, 0x5f
};


/* ********************************************************************************************* *
 * Implementation of HD2Interface
 * ********************************************************************************************* */
HD2Interface::HD2Interface(const USBDeviceDescriptor &descr, const ErrorStack &err, QObject *parent)
  : HD1Interface(descr, err, parent), _firmware(), _rebooted(false)
{
  // pass...
}

RadioInfo
HD2Interface::identifier(const ErrorStack &err) {
  _ready = false;
  if ((! waitReady(err)) || (! readFirmware(err)))
    return RadioInfo();
  uint8_t modelData[7];
  if (! request(0x0f, 0xe800, sizeof(modelData), modelData, err)) {
    errMsg(err) << "Cannot read model string.";
    return RadioInfo();
  }
  QByteArray name(reinterpret_cast<const char *>(modelData), sizeof(modelData));
  if ((model() != name) || (! _firmware.contains("HD2"))) {
    errMsg(err) << "Unknown model '" << name << "', firmware '" << _firmware
                << "', expected an HD2.";
    return RadioInfo();
  }
  return RadioInfo::byID(RadioInfo::HD2);
}

bool
HD2Interface::waitReady(const ErrorStack &err) {
  if (_ready)
    return true;
  // END reboots the radio, even a deaf one; SLC7000 must be the first message after the boot.
  if (! _rebooted) {
    QSerialPort::write("END", 3);
    waitForBytesWritten(1000);
    drain(1000, 10000);
  }
  _rebooted = false;
  QThread::msleep(3000);
  QByteArray reply;
  for (int attempt=0; attempt<5; attempt++) {
    if (transfer(QByteArray("SLC7000"), reply, 7, 2000, ErrorStack()) && ("BJDR380" == reply)) {
      logDebug() << "HD2 in programming mode after " << (attempt+1) << " SLC7000.";
      _ready = true;
      return true;
    }
  }
  errMsg(err) << "No answer to SLC7000 after a reboot: radio off or wrong port?";
  return false;
}

bool
HD2Interface::reboot(const ErrorStack &err) {
  if (! HD1Interface::reboot(err))
    return false;
  _rebooted = true;
  return true;
}

bool
HD2Interface::readFirmware(const ErrorStack &err) {
  QByteArray reply;
  if (! transfer(QByteArray("GetVer"), reply, 35, 2000, err)) {
    errMsg(err) << "No answer to GetVer.";
    return false;
  }
  while (reply.endsWith('\0'))
    reply.chop(1);
  _firmware = QString::fromLatin1(reply);
  logDebug() << "HD2 firmware " << _firmware << ".";
  return true;
}

const QString &
HD2Interface::firmware() const {
  return _firmware;
}

bool
HD2Interface::read_start(uint32_t bank, uint32_t addr, const ErrorStack &err) {
  Q_UNUSED(bank); Q_UNUSED(addr);
  if (_ready)
    return true;
  // As the manufacturer's software: a fresh session, then GetVer.
  return waitReady(err) && readFirmware(err);
}

bool
HD2Interface::write(uint32_t bank, uint32_t addr, uint8_t *data, int nbytes, const ErrorStack &err) {
  if (Info != bank)
    return HD1Interface::write(bank, addr, data, nbytes, err);
  if ((0 != addr) || (16 != nbytes)) {
    errMsg(err) << "The info block is 16 bytes at 0, got " << nbytes << " at " << addr << ".";
    return false;
  }
  return writeFrame(CMD_BANDS, 0, data, nbytes, 0x64, 0x60, err);
}

bool
HD2Interface::startAddressBookWrite(const ErrorStack &err) {
  _ready = false;
  if (! waitReady(err))
    return false;
  const QByteArray start[2][2] = {
    {QByteArray::fromHex("68310701003100000000"), QByteArray::fromHex("68310701003100000000")},
    {QByteArray::fromHex("68310702003100000000"), QByteArray::fromHex("68310802003100000000")}};
  for (const auto &frame: start) {
    QByteArray reply;
    if ((! transfer(frame[0], reply, frame[1].size(), 3000, err)) || (reply != frame[1])) {
      errMsg(err) << "Address book write start " << frame[0].toHex(' ') << ": got "
                  << reply.toHex(' ') << ".";
      return false;
    }
  }
  return true;
}

uint8_t
HD2Interface::readTag(uint8_t cmd, uint16_t addr, uint16_t len) const {
  return tag(cmd, addr, len);
}

uint8_t
HD2Interface::tag(uint8_t cmd, uint16_t addr, uint16_t len) {
  if (0x31 == cmd) {
    int d = int(addr) - 0x88;
    int high = (d >= 0) ? (d >> 8) : -((255 - d) >> 8);  // floor(d/256)
    return uint8_t(0xff - (0x15 + high));
  }
  return uint8_t(0xff - (0x10 + (addr >> 8) + (((addr & 0xff) + len - 1) >> 7)));
}

uint8_t
HD2Interface::codeplugProgress() const {
  return (_writeCount < sizeof(writeProgress)) ? writeProgress[_writeCount] : 0x54;
}
