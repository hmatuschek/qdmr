#include "hd2_callsigndb.hh"

HD2CallsignDB::HD2CallsignDB(QObject *parent)
  : HD1CallsignDB("HD2", parent)
{
  // pass...
}

bool
HD2CallsignDB::encode(UserDatabase *db, const Flags &selection, const ErrorStack &err) {
  if (! HD1CallsignDB::encode(db, selection, err))
    return false;
  // In the order the manufacturer's software writes them, after the HD1's areas.
  for (auto area: {std::make_pair(Offset::blank3(), Offset::blank3Size()),
                   std::make_pair(Offset::blank4(), Offset::blank4Size()),
                   std::make_pair(Offset::blank5(), Offset::blank5Size())}) {
    image(0).addElement(area.first, area.second);
    image(0).element(image(0).numElements()-1).data().fill(char(0xff));
  }
  return true;
}
