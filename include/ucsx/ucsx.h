#ifndef UCSX_H
#define UCSX_H

/**
 * @file ucsx.h
 * @brief Umbrella header for the UCS-X: Extended Unicode implementation.
 *
 * UCS-X extends the Universal Character Set through the Unicodoid SDK.
 * Character spaces: UCS-M, UCS-G, UCS-E, UCS-∞.
 * Encoding forms: UTF-8/16/32 and UTF-G/E/∞-8/16/32.
 */

#include "ucsx_types.h"
#include "ucsx_alloc.h"
#include "ucsx_uint.h"
#include "ucsx_space.h"
#include "ucsx_stability.h"
#include "ucsx_codec.h"
#include "ucsx_convert.h"
#include "ucsx_font.h"
#include "ucsx_icux.h"
#include "ucsx_reports.h"
#include "ucsx_systems.h"

/* UCS-X mirrors of the Unicode specification modules. */
#include "uax/ucsx_uax9_bidi.h"
#include "uax/ucsx_uax14_linebreak.h"
#include "uax/ucsx_uax15_normalization.h"
#include "uax/ucsx_uax24_script.h"
#include "uax/ucsx_uax29_segmentation.h"
#include "uax/ucsx_uax31_identifiers.h"
#include "uax/ucsx_uax34_named_sequences.h"
#include "uax/ucsx_uax42_ucd_xml.h"
#include "uax/ucsx_uax44_ucd.h"
#include "uax/ucsx_uax50_vtl.h"
#include "uts/ucsx_uts10_collation.h"
#include "uts/ucsx_uts18_regex.h"
#include "uts/ucsx_uts35_cldr.h"
#include "uts/ucsx_uts39_security.h"
#include "uts/ucsx_uts55_source_code.h"
#include "uts/ucsx_uts58_links.h"
#include "uts/ucsx_uts61_set_notation.h"
#include "utr/ucsx_utr17_encoding_model.h"
#include "utr/ucsx_utr23_property_model.h"
#include "utr/ucsx_utr25_mathematics.h"
#include "utr/ucsx_utr33_conformance.h"
#include "utr/ucsx_utr59_east_asian_spacing.h"

#define UCSX_VERSION_MAJOR 1
#define UCSX_VERSION_MINOR 0
#define UCSX_VERSION_PATCH 0
#define UCSX_VERSION_STRING "1.0.0"

#endif /* UCSX_H */
