#include "hd1_callsigndb.hh"
#include "logger.hh"
#include <algorithm>


/* ********************************************************************************************* *
 * Implementation of HD1CallsignDB::EntryElement
 * ********************************************************************************************* */
HD1CallsignDB::EntryElement::EntryElement(uint8_t *ptr, size_t size)
  : Codeplug::Element(ptr, size)
{
  // pass...
}

HD1CallsignDB::EntryElement::EntryElement(uint8_t *ptr)
  : EntryElement(ptr, size())
{
  // pass...
}

void
HD1CallsignDB::EntryElement::clear() {
  memset(_data, 0x00, size());
  setUInt8(Offset::type(), 5);  // private call
  memset(_data + Offset::unknown45(), 0xff, 3);
}

bool
HD1CallsignDB::EntryElement::isValid() const {
  return Codeplug::Element::isValid() && (0xffffffff != getUInt32_le(Offset::number()));
}

unsigned int
HD1CallsignDB::EntryElement::number() const {
  return getUInt32_le(Offset::number());
}
void
HD1CallsignDB::EntryElement::setNumber(unsigned int id) {
  setUInt32_le(Offset::number(), id);
}

QString
HD1CallsignDB::EntryElement::name() const {
  return readASCII(Offset::name(), Limit::nameLength(), 0x00);
}
void
HD1CallsignDB::EntryElement::setName(const QString &name) {
  writeASCII(Offset::name(), name, Limit::nameLength(), 0x00);
}

void
HD1CallsignDB::EntryElement::setCity(const QString &city) {
  writeASCII(Offset::city(), city, Limit::cityLength(), 0x00);
}
void
HD1CallsignDB::EntryElement::setProvince(const QString &province) {
  writeASCII(Offset::province(), province, Limit::provinceLength(), 0x00);
}
void
HD1CallsignDB::EntryElement::setCountry(const QString &country) {
  writeASCII(Offset::country(), country, Limit::countryLength(), 0x00);
}

bool
HD1CallsignDB::EntryElement::encode(const UserDatabase::User &user, const ErrorStack &err) {
  Q_UNUSED(err);
  clear();
  setNumber(user.id);
  setName(QString("%1 %2").arg(user.call, user.name).simplified());
  setCity(user.city);
  setProvince(user.state);
  setCountry(user.country);
  return true;
}


/* ********************************************************************************************* *
 * Implementation of HD1CallsignDB
 * ********************************************************************************************* */
HD1CallsignDB::HD1CallsignDB(QObject *parent)
  : HD1CallsignDB("HD1", parent)
{
  // pass...
}

HD1CallsignDB::HD1CallsignDB(const QString &model, QObject *parent)
  : CallsignDB(parent)
{
  addImage(QString("Ailunce %1 address book").arg(model));
}

bool
HD1CallsignDB::encode(UserDatabase *db, const Flags &selection, const ErrorStack &err) {
  unsigned int count = std::min(Limit::entries(), (unsigned int)db->count());
  if (selection.hasCountLimit())
    count = std::min(count, (unsigned int)selection.countLimit());

  // Record pages up to the one holding the first empty record, in whole blocks; then the
  // bitmap, index and blank areas. Everything starts out as 0xff.
  unsigned int recordBytes = ((count*EntryElement::size())/0x400 + 1)*0x400;
  recordBytes = ((recordBytes + Limit::blockSize() - 1)/Limit::blockSize())*Limit::blockSize();
  image(0).addElement(Offset::records(), recordBytes);
  image(0).addElement(Offset::bitmapArea(), Offset::bitmapAreaSize());
  image(0).addElement(Offset::index(), Offset::indexSize());
  image(0).addElement(Offset::blank1(), Offset::blank1Size());
  image(0).addElement(Offset::blank2(), Offset::blank2Size());
  for (int i=0; i<image(0).numElements(); i++)
    image(0).element(i).data().fill(char(0xff));

  QVector<QPair<unsigned int, unsigned int>> order;  // (DMR ID, record number)
  for (unsigned int i=0; i<count; i++) {
    if (! EntryElement(data(Offset::records() + i*EntryElement::size())).encode(db->user(i), err)) {
      errMsg(err) << "Cannot encode address book entry " << i << ".";
      return false;
    }
    order.append({db->user(i).id, i});
  }

  // Bitmap: bit cleared = record in use.
  uint8_t *bitmap = data(Offset::bitmap());
  for (unsigned int i=0; i<count; i++)
    bitmap[i/8] &= ~(1 << (i%8));

  // Index sorted by DMR ID (stable for equal IDs).
  std::sort(order.begin(), order.end());
  uint8_t *index = data(Offset::index());
  for (int i=0; i<order.size(); i++) {
    // The manufacturer's software writes the last entry one too high; do the same.
    uint32_t n = order[i].second + ((i == order.size()-1) ? 1 : 0);
    qToLittleEndian<uint32_t>(n, index + 4*i);
  }

  return true;
}
