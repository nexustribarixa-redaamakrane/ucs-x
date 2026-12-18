#ifndef UCSX_UTS58_LINKS_H
#define UCSX_UTS58_LINKS_H

/**
 * @file ucsx_uts58_links.h
 * @brief UTS #58 Link Detection and Formatting for UCS-X.
 *
 * URLs and email addresses are Unicode text.  Extended code points are
 * unassigned/private-use: they carry no Link_Term, Link_Bracket or Link_Email
 * property and therefore terminate a link.  The SDK algorithms run on a
 * scalar array in which each extended value is substituted by U+0020 (SPACE),
 * which has the same "not part of a link" effect.
 */

#include "ucsx/ucsx_uint.h"

#include "unicodoid/uts/uts58_link_detection.h"

#ifdef __cplusplus
extern "C" {
#endif

/** End of the detected link starting at @p start (see SDK semantics). */
size_t ucsx_uts58_link_detection_end(
    const ucsx_uint* values,
    size_t length,
    size_t start
);

/** Start of the email local part before '@' at @p at_index, or SIZE_MAX. */
size_t ucsx_uts58_email_local_part_start(const ucsx_uint* values, size_t at_index);

/**
 * @brief URL minimal escaping.
 *
 * Delegates for sequences containing only UCS-M values.  Returns SIZE_MAX
 * when any extended value is present: extended code points are not valid URL
 * characters and have no Unicode UTF-8 representation to escape.
 */
size_t ucsx_uts58_minimal_escape_part(
    unicodoid_url_part_t part,
    const ucsx_uint* values,
    size_t length,
    bool is_last,
    uint8_t* out,
    size_t cap
);

#ifdef __cplusplus
}
#endif

#endif /* UCSX_UTS58_LINKS_H */
