#ifndef PLAIN_PLAIMAGETYPE_HPP
#define PLAIN_PLAIMAGETYPE_HPP

#include "plain/core/primitive/PLAPRMType.hpp"

enum class PLAImageType: PLAInt
{
  Raw,
  Jpg,
  Png,
  Pvr,

  kNumberOfItems,
  None = kPLAIntUndefined,
};

#endif //PLAIN_PLAIMAGETYPE_HPP
