#ifndef HD2_CALLSIGNDB_HH
#define HD2_CALLSIGNDB_HH

#include "hd1_callsigndb.hh"

/** The address book of the Ailunce HD2, filled from the call-sign database.
 *
 * Records, bitmap and index are the HD1's (see @c HD1CallsignDB). The HD2's "Write Contacts"
 * session also writes three more areas, always as 0xff: pages @c 0xe8cc–0xe8f3, @c 0x4400 and
 * @c 0xe918–0xedab, in this order after the HD1's areas. The session starts differently (see
 * @c HD2Interface::startAddressBookWrite()).
 *
 * Unlike the manufacturer's software, which writes the record pages only up to its last full
 * 4 KiB block and so loses the records past it (with 400 contacts: 399 and 400), every record
 * page is written.
 * @ingroup hd2 */
class HD2CallsignDB : public HD1CallsignDB
{
  Q_OBJECT

public:
  /** Constructor. */
  explicit HD2CallsignDB(QObject *parent=nullptr);

  bool encode(UserDatabase *db, const Flags &selection=Flags(), const ErrorStack &err=ErrorStack()) override;

public:
  /** Addresses, including the HD2-only areas. */
  struct Offset: HD1CallsignDB::Offset {
    /// @cond DO_NOT_DOCUMENT
    static constexpr unsigned int blank3() { return 0xe8cc*0x400; }
    static constexpr unsigned int blank3Size() { return 0x28*0x400; }
    static constexpr unsigned int blank4() { return 0x4400*0x400; }
    static constexpr unsigned int blank4Size() { return 0x4*0x400; }
    static constexpr unsigned int blank5() { return 0xe918*0x400; }
    static constexpr unsigned int blank5Size() { return 0x494*0x400; }
    /// @endcond
  };
};

#endif // HD2_CALLSIGNDB_HH
