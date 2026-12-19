Subject: UCS-X (extending Unicode past U+10FFFF) and an apology

Hello,

I'm Nexus Tribarixa. For the past while I've been reviving UCS-X, or
"Extended Unicode": a draft proposal Tom Bishop and Richard Cook wrote
between 2007 and 2012 which never got adopted, but which I think is worth a
fresh look. I also owe you an apology for some strange mail I sent in October.

What UCS-X is, briefly. Unicode stops at U+10FFFF, mostly because UTF-16
needed a ceiling. UCS-X leaves that range alone (it calls it UCS-M) and
defines three bigger spaces above it: UCS-G through U+7FFFFFFF, UCS-E through
U+7FFFFFFFFFFFFFFF, and UCS-∞, which has no maximum. It also defines extended
versions of UTF-8, UTF-16 and UTF-32 for each. Below U+10FFFF nothing changes,
byte for byte. Above it, the new forms take over. The old drafts are still at
ucsx.org.

I rebuilt it on Unicodoid, an SDK I maintain for Unicode-like encoding
systems. Unicodoid doesn't assume a character is a Unicode scalar: it's a
64-bit value in whatever value space a system declares, and Unicode is just a
profile you can opt into. It comes with codecs, length-bounded strings,
transcoding, a registry, and Unicode 18.0.0 support in C, C++, C# and Rust.
Using it felt right because UCS-X isn't meant to be its own separate universe.
It's the same character-processing machinery as Unicode, just with a bigger
space.

The new implementation is C11. It handles all four spaces and all nine forms.
The decoders only accept the shortest valid form, and they reject surrogates,
non-minimal length storage, and stray reserved bits; on an error they consume
nothing. Fifteen systems (G, E and ∞, each in 8-bit, 16-bit LE/BE and 32-bit
LE/BE) are registered with Unicodoid, so its codecs and strings work with them
as-is. UCS-∞ is arbitrary precision, since 64 bits is a register width, not a
limit on a character set. There are a bit over nine thousand checks, some of
them generated from the original authors' Perl converter. I also mirrored the
Unicode reports the SDK covers (properties, bidi, normalization,
segmentation, identifiers, collation, regex, security, CLDR, ...) and gave
each one a UCS-X answer for code points above U+10FFFF.

Now the apology part. In October I was mailing you about another project of
mine, SuperUnicode: a bare-metal C99 encoding library (SUCS/ExtSUCS, SUTF)
for the OpenWindows kernel. It's unrelated to UCS-X apart from both being
mine. I can imagine how it looked from your side: an unfamiliar project,
several messages, from a name you'd never seen. I get why you questioned
whether the mail was authentic, and I'm sorry for the hassle. It really was
me. If this message looks suspicious too, don't just bin it: the code is at
github.com/nexustribarixa-redaamakrane/ucs-x, and I'd be happy to answer
anything first.

I'm not asking Unicode to adopt UCS-X. I know how slow that road is. I'd just
like someone to read the idea technically and tell me "no, because..." rather
than ignore it.

Thanks,
Nexus Tribarixa
github.com/nexustribarixa-redaamakrane
