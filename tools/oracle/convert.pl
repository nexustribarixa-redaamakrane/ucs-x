#!/usr/bin/env perl
#
# convert.pl - reference converter for the UCS-X transformation formats.
#
# Originally published with the UCS-X drafts by Tom Bishop and Richard Cook
# (https://ucsx.org/convert-script).  Modernized for the UCS-X revival, 2026:
# strict/warnings, robust handling of truncated input, integer length math,
# canonical U+ notation, and no timing dependency.  The command line and the
# output format are unchanged so that the test-vector generator and the
# differential checker can keep using it as an independent oracle.
#
# Usage:
#   convert.pl [-6|-8|-16|-32|-64|-128] U+HEX
#   convert.pl [-6|-8|-16|-32|-64|-128] HEXUNIT [HEXUNIT ...]
#
# The first argument selects the maximum NUD (number of USV hex digits):
#   -6   UCS-M   U+10FFFF             (default)
#   -8   UCS-G   U+7FFFFFFF
#   -16  UCS-E   U+7FFFFFFFFFFFFFFF
#   -32/-64/-128  UCS-∞ with maxNUD 32/64/128
#
# A U+ argument is encoded.  Hexadecimal code units are decoded (2 digits =
# UTF-X-8 bytes, 4 = UTF-X-16 units, 8 = UTF-X-32 units).  All three forms
# are printed, after an internal round-trip check.

use strict;
use warnings;

my $MAX_CHAIN = 0; # no state; kept for symmetry with the C converters

# ---------------------------------------------------------------------
# Command line
# ---------------------------------------------------------------------

sub usage {
    return "usage: convert.pl [-6|-8|-16|-32|-64|-128] U+HEX\n" .
           "       convert.pl [-6|-8|-16|-32|-64|-128] HEXUNIT [HEXUNIT ...]\n";
}

my $max_nud = 6;
if (@ARGV && $ARGV[0] =~ /^-(\d+)$/) {
    $max_nud = $1 + 0;
    shift @ARGV;
    my $standard = ($max_nud == 6 || $max_nud == 8 || $max_nud == 16 ||
                    ($max_nud >= 32 && ($max_nud & ($max_nud - 1)) == 0));
    die usage() . "error: maxNUD must be 6, 8, 16 or a power of two >= 32\n"
        unless $standard;
}
die usage() unless @ARGV;

my $utf_name = $max_nud == 6  ? 'UTF' :
               $max_nud == 8  ? 'UTF-G' :
               $max_nud == 16 ? 'UTF-E' : "UTF-\xE2\x88\x9E";

# ---------------------------------------------------------------------
# USV helpers
# ---------------------------------------------------------------------

# U+HEX with at least four digits.
sub format_usv {
    my ($h) = @_;
    my $pad = 4 - length($h);
    $pad = 0 if $pad < 0;
    return 'U+' . ('0' x $pad) . $h;
}

# Number of significant hexadecimal digits (0 for zero).
sub nud_of {
    my ($h) = @_;
    $h =~ s/^0+//;
    return length($h);
}

# Number of significant bits (0 for zero).
sub bit_length {
    my ($h) = @_;
    $h =~ s/^0+//;
    return 0 unless length($h);
    my $d = hex(substr($h, 0, 1));
    my $bits = 0;
    while ($d) { ++$bits; $d >>= 1; }
    return $bits + 4 * (length($h) - 1);
}

# Space maximum as a minimal hex string, or undef for the unbounded space.
sub space_max_hex {
    my ($max) = @_;
    return '10FFFF'           if $max == 6;
    return '7FFFFFFF'         if $max == 8;
    return '7FFFFFFFFFFFFFFF' if $max == 16;
    return undef;             # UCS-∞ (the top-digit rule still applies)
}

# True when $h (minimal hex, no leading zeros) is a scalar value allowed by
# maxNUD: NUD < maxNUD, or NUD == maxNUD with a most significant digit 1..7.
sub is_valid_usv {
    my ($h, $max) = @_;
    $h =~ s/^0+//;
    my $n = length($h);
    return 1 if $n == 0;
    return 0 if $n > $max;
    my $max_hex = space_max_hex($max);
    if (defined $max_hex) {
        return 1 if $n < length($max_hex);
        return 1 if $n == length($max_hex) && $h le $max_hex;
        return 0;
    }
    return 0 if $n == $max && hex(substr($h, 0, 1)) > 7;
    return 1;
}

sub all_trailing {
    my (@units) = @_;
    for my $u (@units) {
        return 0 unless defined $u;
        my $v = hex($u);
        return 0 if $v < 0x80 || $v > 0xBF;
    }
    return 1;
}

# Pack three hexadecimal digits per byte pair.
sub pack_three_per_pair {
    my ($prefix, $digits) = @_;
    my $out = $prefix;
    while ($digits =~ s/^(.)(.)(.)//) {
        my ($x, $y, $z) = (hex($1), hex($2), hex($3));
        $out .= sprintf ' %02X %02X', (0x80 | ($x << 2) | ($y >> 2)),
                                     (0x80 | (($y & 3) << 4) | $z);
    }
    return $out;
}

# Unpack byte pairs into hexadecimal digits.
sub unpack_three_per_pair {
    my (@units) = @_;
    my $digits = '';
    while (@units) {
        my $u = shift @units;
        my $v = shift @units;
        return undef unless defined $u && defined $v;
        my ($a, $b) = (hex($u), hex($v));
        return undef unless ($a & 0xC0) == 0x80 && ($b & 0xC0) == 0x80;
        $digits .= sprintf '%X%X%X', (($a & 0x3F) >> 2),
                                     (((($a & 3) << 2) | (($b & 0x3F) >> 4))),
                                     ($b & 0x0F);
    }
    return $digits;
}

# ---------------------------------------------------------------------
# UTF-X-8 encoding
# ---------------------------------------------------------------------

sub encode_utf8_classic {
    my ($x) = @_;
    return sprintf '%02X', $x if $x <= 0x7F;
    return sprintf '%02X %02X', 0xC0 | ($x >> 6), 0x80 | ($x & 0x3F)
        if $x <= 0x7FF;
    return sprintf '%02X %02X %02X', 0xE0 | ($x >> 12),
        0x80 | (($x >> 6) & 0x3F), 0x80 | ($x & 0x3F)
        if $x <= 0xFFFF;
    return sprintf '%02X %02X %02X %02X', 0xF0 | ($x >> 18),
        0x80 | (($x >> 12) & 0x3F), 0x80 | (($x >> 6) & 0x3F), 0x80 | ($x & 0x3F)
        if $x <= 0x1FFFFF;
    return sprintf '%02X %02X %02X %02X %02X', 0xF8 | ($x >> 24),
        0x80 | (($x >> 18) & 0x3F), 0x80 | (($x >> 12) & 0x3F),
        0x80 | (($x >> 6) & 0x3F), 0x80 | ($x & 0x3F)
        if $x <= 0x3FFFFFF;
    return sprintf '%02X %02X %02X %02X %02X %02X', 0xFC | ($x >> 30),
        0x80 | (($x >> 24) & 0x3F), 0x80 | (($x >> 18) & 0x3F),
        0x80 | (($x >> 12) & 0x3F), 0x80 | (($x >> 6) & 0x3F), 0x80 | ($x & 0x3F);
}

sub encode_utf8 {
    my ($h) = @_;
    my $nud = nud_of($h);
    my $bits = bit_length($h);

    if ($nud < 8 || ($nud == 8 && hex(substr($h, 0, 1)) <= 7)) {
        return encode_utf8_classic(hex($h));
    }
    if ($bits <= 71) {
        if ($bits <= 36) {
            my $padded = ('0' x (9 - $nud)) . $h;
            return pack_three_per_pair('FE', $padded);
        }
        my $padded = ('0' x (18 - $nud)) . $h;
        return pack_three_per_pair('FF', $padded);
    }

    # Length-storage form.
    my $nme = $nud - 18;
    my $nme_hex = sprintf '%X', $nme;
    my $out = 'FF';
    $out .= ' B4' x (length($nme_hex) - 1);
    $out .= join('', map { ' A' . $_ } split //, $nme_hex);
    my $pad = (3 - $nud % 3) % 3;
    my $padded = ('0' x $pad) . $h;
    return $out . pack_three_per_pair('', $padded);
}

# ---------------------------------------------------------------------
# UTF-X-8 decoding
# ---------------------------------------------------------------------

sub decode_utf8 {
    my ($units, $max) = @_;
    my $first = shift @$units;
    return undef unless defined $first;
    my $b0 = hex($first);
    return undef if $b0 > 0xFF;

    if ($b0 < 0x80) {
        return $b0 == 0 ? '' : sprintf('%X', $b0);
    }
    return undef if $b0 < 0xC2;

    if ($b0 == 0xFE) {
        my @trail = splice @$units, 0, 6;
        return undef unless @trail == 6 && all_trailing(@trail);
        my $h = unpack_three_per_pair(@trail);
        return undef unless defined $h;
        $h =~ s/^0+//;
        return $h;
    }
    if ($b0 == 0xFF) {
        my $b1 = shift @$units;
        return undef unless defined $b1;
        my $v1 = hex($b1);
        return undef if $v1 < 0x80 || $v1 > 0xBF;
        if ($v1 <= 0x9F) {
            my @trail = splice @$units, 0, 11;
            return undef unless @trail == 11 && all_trailing(@trail);
            my $h = unpack_three_per_pair($b1, @trail);
            return undef unless defined $h;
            $h =~ s/^0+//;
            return $h;
        }
        # Length-storage form: feed $b1 back and parse.
        unshift @$units, $b1;
        my $before = 0;
        while (@$units && $units->[0] eq 'B4') { shift @$units; ++$before; }
        my @digits;
        for my $k (0 .. $before) {
            my $b = shift @$units;
            return undef unless defined $b;
            my $v = hex($b);
            return undef unless ($v & 0xF0) == 0xA0;
            return undef if $k == 0 && $before > 0 && ($v & 0x0F) == 0;
            push @digits, $v & 0x0F;
        }
        return undef if @digits > 15; # beyond any practical maxNUD
        my $nme = 0;
        $nme = $nme * 16 + $_ for @digits;
        my $nud = $nme + 18;
        my $usv_bytes = int(($nud + 2) / 3) * 2;
        return undef unless @$units == $usv_bytes;
        my $h = unpack_three_per_pair(@$units);
        return undef unless defined $h;
        $h =~ s/^0+//;
        return undef unless length($h) == $nud;
        return $h;
    }

    # Classic 2-6 byte forms.
    my $n = $b0 < 0xE0 ? 2 : $b0 < 0xF0 ? 3 : $b0 < 0xF8 ? 4 : $b0 < 0xFC ? 5 : 6;
    my @trail = splice @$units, 0, $n - 1;
    return undef unless @trail == $n - 1 && all_trailing(@trail);
    my $value = $b0 & ((1 << (7 - $n)) - 1);
    $value = ($value << 6) | (hex($_) & 0x3F) for @trail;
    return $value == 0 ? '' : sprintf('%X', $value);
}

# ---------------------------------------------------------------------
# UTF-X-16
# ---------------------------------------------------------------------

sub hex_to_bin {
    my ($s) = @_;
    $s =~ s/(.)/${\ sprintf('%04b', hex($1)) }/ge;
    $s =~ s/^0+//;
    return $s;
}

sub bin_to_hex {
    my ($bits) = @_;
    $bits = '0' x ((4 - length($bits) % 4) % 4) . $bits;
    my $hex = '';
    while ($bits =~ s/^(.{4})//) {
        $hex .= sprintf '%X', oct("0b$1");
    }
    return $hex;
}

sub encode_utf16 {
    my ($h) = @_;
    my $nud = nud_of($h);
    if ($nud <= 4) {
        return sprintf '%04X', hex($h);
    }
    if ($nud < 6 || ($nud == 6 && hex($h) <= 0x10FFFF)) {
        my $n = hex($h);
        return sprintf '%04X %04X', (0xD800 | (($n - 0x10000) >> 10)),
                                    (0xDC00 | ($n & 0x3FF));
    }

    my $bits_needed = bit_length($h);
    my @bin = split //, hex_to_bin($h);
    my $out = '';
    if ($bits_needed <= 90) {
        my $n_units = 3 + int(($bits_needed - 19) / 8);
        my $bits_avail = 11 - $n_units;
        my $padding = $bits_avail + 9 * ($n_units - 1) - $bits_needed;
        unshift @bin, ('0') x $padding;
        my $unit_bits = '1101110' . ('1' x ($n_units - 3)) . '0';
        $unit_bits .= shift @bin for 1 .. $bits_avail;
        $out = bin_to_hex($unit_bits);
        for (1 .. $n_units - 1) {
            my $u = '1101111';
            $u .= shift @bin for 1 .. 9;
            $out .= ' ' . bin_to_hex($u);
        }
        return $out;
    }

    # Thirteen or more units.
    my $nmt = $nud - 23;
    my $len_units = 1;
    for (my $t = $nmt; $t > 0xFF; $t >>= 8) { ++$len_units; }
    my $usv_units = int(($bits_needed + 8) / 9);
    $out = 'DDFF';
    $out .= ' DFB4' x ($len_units - 1);
    for (my $k = $len_units - 1; $k >= 0; --$k) {
        $out .= sprintf ' DE%02X', ($nmt >> (8 * $k)) & 0xFF;
    }
    my $padding = 9 * $usv_units - $bits_needed;
    unshift @bin, ('0') x $padding;
    for my $i (0 .. $usv_units - 1) {
        my $u = '1101111';
        $u .= shift @bin for 1 .. 9;
        $out .= ' ' . bin_to_hex($u);
    }
    return $out;
}

sub decode_utf16 {
    my ($units) = @_;
    my $unit = shift @$units;
    return undef unless defined $unit;
    my $h = hex($unit);
    return undef if $h > 0xFFFF;

    if ($h < 0xDC00 || $h > 0xDFFF) {
        if ($h < 0xD800 || $h > 0xDFFF) {
            return $h == 0 ? '' : sprintf('%X', $h);
        }
        my $lo = shift @$units;
        return undef unless defined $lo;
        my $l = hex($lo);
        return undef if $l < 0xDC00 || $l > 0xDFFF;
        return sprintf '%X', 0x10000 + (($h - 0xD800) << 10) + ($l - 0xDC00);
    }

    # DE00..DFFF are trailing units; they cannot start a code.
    return undef if $h >= 0xDE00 && $h <= 0xDFFF;

    my $usv = '';
    my $nybble = 0;
    my $nybble_bit_count = 0;
    my $n_usv_units;
    if ($unit ne 'DDFF') {
        my $n_units = 3;
        my $mask = 1 << 8;
        while ($h & $mask) { ++$n_units; $mask >>= 1; }
        return undef if $n_units > 11;
        my $bits_avail = 11 - $n_units;
        $n_usv_units = $n_units - 1;
        return undef unless @$units == $n_usv_units;
        my $code_bits = $bits_avail + 9 * $n_usv_units;
        my $mod = $code_bits % 4;
        $nybble_bit_count = $mod ? (4 - $mod) : 0;
        while ($bits_avail--) {
            $mask >>= 1;
            $nybble = ($nybble << 1) | (($h & $mask) ? 1 : 0);
            if (++$nybble_bit_count == 4) {
                $usv .= sprintf '%X', $nybble;
                $nybble_bit_count = $nybble = 0;
            }
        }
    } else {
        my $before = 0;
        while (@$units && $units->[0] eq 'DFB4') { shift @$units; ++$before; }
        my $len = shift @$units;
        return undef unless defined $len;
        return undef unless (hex($len) & 0xFF00) == 0xDE00;
        my $nmt = hex($len) & 0xFF;
        for (1 .. $before) {
            my $b = shift @$units;
            return undef unless defined $b;
            return undef unless (hex($b) & 0xFF00) == 0xDE00;
            $nmt = ($nmt << 8) | (hex($b) & 0xFF);
        }
        my $nud = $nmt + 23;
        $n_usv_units = scalar @$units;
        my $code_bits = 9 * $n_usv_units;
        return undef if $code_bits < $nud * 4 - 3;
        my $mod = $code_bits % 4;
        $nybble_bit_count = $mod ? (4 - $mod) : 0;
    }

    while ($n_usv_units--) {
        my $u = shift @$units;
        return undef unless defined $u;
        my $v = hex($u);
        return undef if $v < 0xDE00 || $v > 0xDFFF;
        my $mask = 1 << 8;
        while ($mask) {
            $nybble = ($nybble << 1) | (($v & $mask) ? 1 : 0);
            $mask >>= 1;
            if (++$nybble_bit_count == 4) {
                $usv .= sprintf '%X', $nybble;
                $nybble_bit_count = $nybble = 0;
            }
        }
    }
    $usv =~ s/^0+//;
    return $usv;
}

# ---------------------------------------------------------------------
# UTF-X-32
# ---------------------------------------------------------------------

sub encode_utf32 {
    my ($h) = @_;
    my $nud = nud_of($h);
    my $top = hex(substr($h, 0, 1));
    if ($nud < 8 || ($nud == 8 && $top != 0xE && $top != 0xF)) {
        return ('0' x (8 - $nud)) . $h;
    }
    if ($nud < 14 || ($nud == 14 && $top != 0xE && $top != 0xF)) {
        my $padded = ('0' x (14 - $nud)) . $h;
        $padded =~ s/^(.......)/F$1 E/;
        return $padded;
    }
    if ($nud < 20) {
        my $padded = ('0' x (20 - $nud)) . $h;
        my $first = substr($padded, 0, 6);
        my $rest = substr($padded, 6);
        my $out = "FF$first";
        while ($rest =~ s/^(.......)//) { $out .= " E$1"; }
        return $out;
    }

    my $nm = $nud - 20;
    my $nm_hex = sprintf '%X', $nm;
    my $before = length($nm_hex) - 1;
    my $nybbles_needed = 1 + 2 * ($before + 1) + $nud;
    my $units = int(($nybbles_needed + 6) / 7);
    my $padding = $units * 7 - $nybbles_needed;
    my $digits = ('B' x $before) . 'A' . $nm_hex . ('0' x $padding) . $h;
    my $out = 'FF' . substr($digits, 0, 6, '');
    while ($digits =~ s/^(.......)//) { $out .= " E$1"; }
    return $out;
}

sub decode_utf32 {
    my ($units) = @_;
    my $unit = shift @$units;
    return undef unless defined $unit;
    my $u = $unit;
    $u =~ s/^0+//;
    my $len = length($u);
    $u = ('0' x (4 - $len)) . $u if $len < 4;
    return undef if $len > 8;

    if (length($u) < 8 || $u le 'DFFFFFFF') {
        $u =~ s/^0+//;
        return $u;
    }
    return undef if $u =~ /^E/;

    if ($u !~ /^FF/) {
        my $second = shift @$units;
        return undef unless defined $second && $second =~ /^E/;
        my $joined = substr($u, 1) . substr($second, 1);
        $joined =~ s/^0+//;
        return undef if length($joined) < 8 ||
                        (length($joined) == 8 && $joined lt 'E0000000');
        return $joined;
    }

    my $rest = substr($u, 2);
    my $digits = $rest;
    while (@$units) {
        my $next = shift @$units;
        return undef unless defined $next && $next =~ /^E/;
        $digits .= substr($next, 1);
    }
    if (substr($digits, 0, 1) eq '0') {
        my $value = substr($digits, 1);
        $value =~ s/^0+//;
        return undef if length($value) < 14 ||
                        (length($value) == 14 && $value lt 'E0000000000000');
        return $value;
    }
    my $before = 0;
    while ($before < length($digits) && substr($digits, $before, 1) eq 'B') {
        ++$before;
    }
    return undef unless substr($digits, $before, 1) eq 'A';
    my $nm_hex = substr($digits, $before + 1, $before + 1);
    return undef if length($nm_hex) > 15;
    my $nud = 20 + hex($nm_hex);
    my $value = substr($digits, 2 * ($before + 1));
    $value =~ s/^0+//;
    return undef unless length($value) == $nud;
    return $value;
}

# ---------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------

my ($usv, $u8, $u16, $u32);
if ($ARGV[0] =~ /^U\+/i) {
    my $h = uc($ARGV[0]);
    $h =~ s/^U\+//;
    die "Invalid input.\n" unless $h =~ /^[0-9A-F]+$/;
    $usv = $h;
    $usv =~ s/^0+//;
} else {
    my @units = map { uc } @ARGV;
    for (@units) { die "Invalid input.\n" unless /^[0-9A-F]+$/; }
    my $width = length($units[0]);
    my $h;
    if ($width <= 2) {
        my @copy = @units;
        $h = decode_utf8(\@copy, $max_nud);
    } elsif ($width <= 4) {
        my @copy = @units;
        $h = decode_utf16(\@copy);
    } else {
        my @copy = @units;
        $h = decode_utf32(\@copy);
    }
    die "Invalid input.\n" unless defined $h;
    $usv = $h;
}

die "Invalid input.\n" unless is_valid_usv($usv, $max_nud);
$usv =~ s/^0+//;

$u8  = encode_utf8($usv)  unless defined $u8;
$u16 = encode_utf16($usv) unless defined $u16;
$u32 = encode_utf32($usv) unless defined $u32;

# Round-trip check: every form must decode back to the same value.
for my $check ([$u8, \&decode_utf8, '8'], [$u16, \&decode_utf16, '16'],
               [$u32, \&decode_utf32, '32']) {
    my ($code, $decoder) = @$check;
    my @units = split ' ', $code;
    my $back = $decoder->(\@units, $max_nud);
    die "Invalid input.\n" unless defined $back && $back eq $usv;
}

print 'USV = ', format_usv($usv), "\n";
printf "%-9s = %s\n", "$utf_name-8", $u8;
printf "%-9s = %s\n", "$utf_name-16", $u16;
printf "%-9s = %s\n", "$utf_name-32", $u32;
