#include "hd2.hh"
#include "hd2_interface.hh"
#include "hd2_codeplug.hh"
#include "hd2_callsigndb.hh"
#include "hd2_limits.hh"

RadioLimits *HD2::_hd2limits = nullptr;

HD2::HD2(HD2Interface *device, QObject *parent)
  : HD1("Ailunce HD2", device, new HD2Codeplug(), new HD2CallsignDB(), parent)
{
  // pass...
}

RadioInfo
HD2::defaultRadioInfo() {
  return RadioInfo(RadioInfo::HD2, "hd2", "HD2", "Ailunce", {HD2Interface::interfaceInfo()});
}

const RadioLimits &
HD2::limits() const {
  if (nullptr == _hd2limits)
    _hd2limits = new HD2Limits();
  return *_hd2limits;
}
