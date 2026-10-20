#ifndef HD1_CALLSIGNDB_HH
#define HD1_CALLSIGNDB_HH

#include "callsigndb.hh"
#include "codeplug.hh"
#include "userdatabase.hh"

/** The address book of the Ailunce HD1, filled from the call-sign database.
 *
 * The address book is written in a session of its own (no timestamp frame, no preamble reads),
 * as 4 KiB blocks of @c 0x31 pages. This class holds those blocks in one image, at byte
 * addresses (page × 0x400):
 * <table>
 *  <tr><th>Address</th><th>Content</th></tr>
 *  <tr><td>0x0000…</td><td>Records of 0x48 bytes, as @c HD1Codeplug::ContactElement (call type
 *    5, private call); after the last one at least one empty (0xff) record</td></tr>
 *  <tr><td>0x1b77 × 0x400 + 0x100</td><td>Usage bitmap: bit k (LSB first) cleared = record k
 *    in use</td></tr>
 *  <tr><td>0x2050 × 0x400</td><td>Index: LE32 record numbers sorted by DMR ID. The
 *    manufacturer's software writes the last entry one too high; so does this class.</td></tr>
 * </table>
 * The pages around the bitmap and index are 0xff; @c 0x22c0 and @c 0x3e34–0x3fcb are always
 * written as 0xff, as the manufacturer's software does.
 *
 * @ingroup hd1 */
class HD1CallsignDB : public CallsignDB
{
  Q_OBJECT

public:
  /** One address book record. */
  class EntryElement: public Codeplug::Element
  {
  protected:
    /** Hidden constructor. */
    EntryElement(uint8_t *ptr, size_t size);

  public:
    /** Constructor. */
    explicit EntryElement(uint8_t *ptr);
    /** Size of a record. */
    static constexpr unsigned int size() { return 0x0048; }
    void clear() override;
    bool isValid() const override;

    /** Returns the DMR ID. */
    virtual unsigned int number() const;
    /** Sets the DMR ID. */
    virtual void setNumber(unsigned int id);
    /** Returns the name (shown on the radio). */
    virtual QString name() const;
    /** Sets the name. */
    virtual void setName(const QString &name);
    /** Sets the city. */
    virtual void setCity(const QString &city);
    /** Sets the province (state). */
    virtual void setProvince(const QString &province);
    /** Sets the country. */
    virtual void setCountry(const QString &country);

    /** Encodes a user as a private call: name "<call> <name>". */
    virtual bool encode(const UserDatabase::User &user, const ErrorStack &err=ErrorStack());

  public:
    /** Some limits. */
    struct Limit: Codeplug::Element::Limit {
      static constexpr unsigned int nameLength() { return 16; }      ///< Name length.
      static constexpr unsigned int cityLength() { return 16; }      ///< City length.
      static constexpr unsigned int provinceLength() { return 16; }  ///< Province length.
      static constexpr unsigned int countryLength() { return 16; }   ///< Country length.
    };

  protected:
    /** Some internal offsets. */
    struct Offset: Codeplug::Element::Offset {
      /// @cond DO_NOT_DOCUMENT
      static constexpr unsigned int number() { return 0x00; }
      static constexpr unsigned int type() { return 0x04; }
      static constexpr unsigned int name() { return 0x05; }
      static constexpr unsigned int city() { return 0x15; }
      static constexpr unsigned int province() { return 0x25; }
      static constexpr unsigned int country() { return 0x35; }
      static constexpr unsigned int unknown45() { return 0x45; }
      /// @endcond
    };
  };

  /** Some limits. */
  struct Limit {
    /** Records that end before the bitmap area (page 0x1b74). */
    static constexpr unsigned int entries() { return 99950; }
    /** Size of a write block. */
    static constexpr unsigned int blockSize() { return 0x1000; }
  };

  /** Some addresses. */
  struct Offset {
    /// @cond DO_NOT_DOCUMENT
    static constexpr unsigned int records() { return 0x0000; }
    static constexpr unsigned int bitmapArea() { return 0x1b74*0x400; }
    static constexpr unsigned int bitmapAreaSize() { return 0x10*0x400; }
    static constexpr unsigned int bitmap() { return 0x1b77*0x400 + 0x100; }
    static constexpr unsigned int index() { return 0x2050*0x400; }
    static constexpr unsigned int indexSize() { return 0x188*0x400; }
    static constexpr unsigned int blank1() { return 0x22c0*0x400; }
    static constexpr unsigned int blank1Size() { return 0x4*0x400; }
    static constexpr unsigned int blank2() { return 0x3e34*0x400; }
    static constexpr unsigned int blank2Size() { return 0x198*0x400; }
    /// @endcond
  };

public:
  /** Constructor. */
  explicit HD1CallsignDB(QObject *parent=nullptr);

protected:
  /** For related models: the image is named after @c model. */
  HD1CallsignDB(const QString &model, QObject *parent);

public:

  bool encode(UserDatabase *db, const Flags &selection=Flags(), const ErrorStack &err=ErrorStack()) override;
};

#endif // HD1_CALLSIGNDB_HH
