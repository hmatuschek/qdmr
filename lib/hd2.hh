/** @defgroup hd2 Ailunce HD2
 * Device specific classes for the Ailunce HD2 (also sold as Retevis Ailunce HD2). The HD2 is
 * programmed like the HD1, see @ref hd1.
 * @ingroup dsc */
#ifndef HD2_HH
#define HD2_HH

#include "hd1.hh"

class HD2Interface;

/** Implements an interface to the Ailunce HD2.
 *
 * Downloads and uploads work as on the HD1 (see @c HD1), with the HD2's regions, interface and
 * address book.
 *
 * @ingroup hd2 */
class HD2 : public HD1
{
  Q_OBJECT

public:
  /** Takes ownership of the interface. */
  explicit HD2(HD2Interface *device=nullptr, QObject *parent=nullptr);

  /** Radio info for the HD2. */
  static RadioInfo defaultRadioInfo();

  const RadioLimits &limits() const override;

protected:
  /** The limits, created on first use. */
  static RadioLimits *_hd2limits;
};

#endif // HD2_HH
