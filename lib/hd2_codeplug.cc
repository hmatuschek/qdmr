#include "hd2_codeplug.hh"
#include "logger.hh"


/* ********************************************************************************************* *
 * Implementation of HD2Codeplug::Regions
 * ********************************************************************************************* */
QList<HD1Codeplug::Region>
HD2Codeplug::Regions::elements() {
  const uint32_t page = HD1Interface::pageSize();
  return {
    {HD1Interface::Small, 0x0000, 0x180},
    {HD1Interface::Small, 0x2000, 0x300},
    {HD1Interface::Small, 0x2900, 0x3280},
    {HD1Interface::Small, 0xe000, 0x40},
    {HD1Interface::Small, 0xe800, 0x07},
    {HD1Interface::Bulk,  0x1b84*page, 0x24c*page},
    {HD1Interface::Bulk,  0x1df8*page, 0x00c*page},
    {HD1Interface::Bulk,  0x21d8*page, 0x050*page},
    {HD1Interface::Bulk,  0x4000*page, 0x001*page},
    {HD1Interface::Bulk,  0x4280*page, 0x003*page},
    {HD1Interface::Info,  0x0000, 0x10},
  };
}

QList<HD1Codeplug::Region>
HD2Codeplug::Regions::reads() {
  const uint32_t page = HD1Interface::pageSize();
  return {
    {HD1Interface::Info,  0x0000, 0x10},
    {HD1Interface::Small, 0xe800, 0x07},       // model, "IHD8580"
    {HD1Interface::Small, 0x2950, 0x40},       // also part of 0x2900 below
    {HD1Interface::Small, 0x0000, 0x180},
    {HD1Interface::Small, 0x2000, 0x300},
    {HD1Interface::Small, 0x2900, 0x3280},
    {HD1Interface::Bulk,  0x1b84*page, 0x24c*page},
    {HD1Interface::Bulk,  0x21d8*page, 0x050*page},
    {HD1Interface::Bulk,  0x1df8*page, 0x00c*page},
    {HD1Interface::Bulk,  0x4000*page, 0x001*page},
    {HD1Interface::Bulk,  0x4280*page, 0x003*page},
    {HD1Interface::Small, 0xe000, 0x40},
  };
}

QList<HD1Codeplug::Region>
HD2Codeplug::Regions::writes() {
  const uint32_t page = HD1Interface::pageSize();
  // Bytes past the read are sent as 0xff (0x5b80-0x5bbf, pages 0x4001-0x4003 and 0x4283).
  return {
    {HD1Interface::Small, 0x0000, 0x180},
    {HD1Interface::Small, 0x2000, 0x300},
    {HD1Interface::Small, 0x2900, 0x3280},
    {HD1Interface::Small, 0x5b40, 0x80},       // again, plus 0x5b80..0x5bbf as 0xff
    {HD1Interface::Bulk,  0x1b84*page, 0x24c*page},
    {HD1Interface::Bulk,  0x21d8*page, 0x050*page},
    {HD1Interface::Bulk,  0x1df8*page, 0x00c*page},
    {HD1Interface::Bulk,  0x4000*page, 0x004*page},
    {HD1Interface::Bulk,  0x4280*page, 0x004*page},
    {HD1Interface::Info,  0x0000, 0x10},       // the band limits, command 0x0e
  };
}


/* ********************************************************************************************* *
 * Implementation of HD2Codeplug
 * ********************************************************************************************* */
HD2Codeplug::HD2Codeplug(QObject *parent)
  : HD1Codeplug("HD2", Regions::elements(), parent)
{
  // pass...
}

unsigned int
HD2Codeplug::frameCount(const QList<Region> &regions) {
  unsigned int n = 0;
  for (const Region &r: regions)
    n += (r.size + Region::writeFrameSize(r.bank) - 1)/Region::writeFrameSize(r.bank);
  return n;
}

QList<HD1Codeplug::Region>
HD2Codeplug::readRegions() const {
  return Regions::reads();
}

QList<HD1Codeplug::Region>
HD2Codeplug::writeRegions() const {
  return Regions::writes();
}

unsigned int
HD2Codeplug::zoneCount() const {
  return Limit::zones();
}

unsigned int
HD2Codeplug::channelNameLength() const {
  return Limit::channelNameLength();
}
