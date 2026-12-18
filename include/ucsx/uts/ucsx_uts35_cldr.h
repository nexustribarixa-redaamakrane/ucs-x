#ifndef UCSX_UTS35_CLDR_H
#define UCSX_UTS35_CLDR_H

/**
 * @file ucsx_uts35_cldr.h
 * @brief UTS #35 Unicode Common Locale Data & Rules (CLDR) for UCS-X.
 *
 * This is the aggregate header of the UCS-X CLDR layer.  It includes the nine
 * CLDR parts and exposes a per-value profile:
 *
 *   core          repertoire boundary and UTF-8/ASCII conversion policies
 *   numbers       digit classification and ASCII number parsing
 *   dates         date-pattern field analysis
 *   collation     UCS-X collation and locale collation settings
 *   general       locale display data and weekday matching
 *   keyboards     keyboard identifier construction
 *   messageformat message-pattern scanning and plural selection
 *   person_names  person-name field data
 *   supplemental  time zones and day periods
 *
 * Every part is UCS-X-native: it operates on ucsx_uint values, defines what
 * happens for extended code points (beyond U+10FFFF), and delegates only the
 * Unicode locale data itself to the Unicodoid SDK.
 */

#include "ucsx/ucsx_uint.h"

#include "ucsx_uts35_cldr/cldr_core.h"
#include "ucsx_uts35_cldr/cldr_numbers.h"
#include "ucsx_uts35_cldr/cldr_dates.h"
#include "ucsx_uts35_cldr/cldr_collation.h"
#include "ucsx_uts35_cldr/cldr_general.h"
#include "ucsx_uts35_cldr/cldr_keyboards.h"
#include "ucsx_uts35_cldr/cldr_messageformat.h"
#include "ucsx_uts35_cldr/cldr_person_names.h"
#include "ucsx_uts35_cldr/cldr_supplemental.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Per-part membership profile of one UCS-X value. */
typedef struct ucsx_uts35_cldr_profile {
    bool repertoire;        /**< core: value belongs to the CLDR repertoire */
    bool number;            /**< numbers: value is number syntax */
    bool date_pattern;      /**< dates: value is date-pattern syntax */
    bool collatable;        /**< collation: value can be collated */
    bool general_text;      /**< general: value can appear in locale text */
    bool keyboard_text;     /**< keyboards: value can appear in a key id */
    bool message_pattern;   /**< messageformat: value is pattern syntax/text */
    bool person_name_text;  /**< person_names: value can appear in a name */
    bool supplemental_text; /**< supplemental: value can appear in that data */
} ucsx_uts35_cldr_profile_t;

/**
 * @brief Compute the CLDR part profile of one UCS-X value.
 *
 * Calls every one of the nine parts.  Extended code points are outside the
 * CLDR repertoire; the individual parts decide whether they are literal text
 * or invalid syntax.
 */
ucsx_status_t ucsx_uts35_cldr_profile(
    const ucsx_uint* value,
    ucsx_uts35_cldr_profile_t* out
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS35_CLDR_H */
