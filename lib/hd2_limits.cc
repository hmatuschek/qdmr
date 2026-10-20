#include "hd2_limits.hh"
#include "hd2_codeplug.hh"

HD2Limits::HD2Limits(QObject *parent)
  : HD1Limits(HD2Codeplug::Limit::zones(), HD2Codeplug::Limit::channelNameLength(), parent)
{
  // pass...
}
