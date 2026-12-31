# Wacoustic

A physically modelled acoustic guitar. Early days: an offline Python model of a steel-string guitar, no plug-in yet.

    python model/fit.py <Meta steel guitar wav folder>                      # measures model/params.json
    python model/compare.py <Meta steel guitar wav folder> <output folder>  # recordings and model side by side
    python model/compare.py <wav folder> <output folder> <qualified_selected_impulses.mat>   # also on bodies from Mores' archive

Notes are named by string and fret: key = 20 x string + fret, string 0 the low E.

The recordings are Meta Open Sound's steel guitar (CC0); they are not in this repository (release `meta-steel-guitar-v1.0.1` of
https://github.com/facebookincubator/Meta-open-sound). Licence: MIT. See CREDITS.md.
