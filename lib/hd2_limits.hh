#ifndef HD2_LIMITS_HH
#define HD2_LIMITS_HH

#include "hd1_limits.hh"

/** Limits of the Ailunce HD2: the HD1's, with 256 zones and 12-character channel names.
 * @ingroup hd2 */
class HD2Limits : public HD1Limits
{
  Q_OBJECT

public:
  /** Constructor. */
  explicit HD2Limits(QObject *parent=nullptr);
};

#endif // HD2_LIMITS_HH
