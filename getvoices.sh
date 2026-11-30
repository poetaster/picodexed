#!/bin/sh

# Get voices from
# https://yamahablackboxes.com/collection/yamaha-dx7-synthesizer/patches/

mkdir -p voices

DIR="https://yamahablackboxes.com/patches/dx7/factory"

wget -c "${DIR}"/rom1a.syx -O voices/rom1a.syx
wget -c "${DIR}"/rom1b.syx -O voices/rom1b.syx
wget -c "${DIR}"/rom2a.syx -O voices/rom2a.syx
wget -c "${DIR}"/rom2b.syx -O voices/rom2b.syx
wget -c "${DIR}"/rom3a.syx -O voices/rom3a.syx
wget -c "${DIR}"/rom3b.syx -O voices/rom3b.syx
wget -c "${DIR}"/rom4a.syx -O voices/rom4a.syx
wget -c "${DIR}"/rom4b.syx -O voices/rom4b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc101a.syx -O voices/vrc101a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc101b.syx -O voices/vrc101b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc102a.syx -O voices/vrc102a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc102b.syx -O voices/vrc102b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc103a.syx -O voices/vrc103a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc103b.syx -O voices/vrc103b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc104a.syx -O voices/vrc104a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc104b.syx -O voices/vrc104b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc105a.syx -O voices/vrc105a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc105b.syx -O voices/vrc105b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc106a.syx -O voices/vrc106a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc106b.syx -O voices/vrc106b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc107a.syx -O voices/vrc107a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc107b.syx -O voices/vrc107b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc108a.syx -O voices/vrc108a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc108b.syx -O voices/vrc108b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc109a.syx -O voices/vrc109a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc109b.syx -O voices/vrc109b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc110a.syx -O voices/vrc110a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc110b.syx -O voices/vrc110b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc111a.syx -O voices/vrc111a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc111b.syx -O voices/vrc111b.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc112a.syx -O voices/vrc112a.syx
wget -c https://yamahablackboxes.com/patches/dx7/vrc/vrc112b.syx -O voices/vrc112b.syx
wget -c https://yamahablackboxes.com/patches/dx7/greymatter/2.syx -O voices/z-greymatter-2.syx
wget -c https://yamahablackboxes.com/patches/dx7/greymatter/5.syx -O voices/z-greymatter-5.syx
wget -c https://yamahablackboxes.com/patches/dx7/greymatter/7.syx -O voices/z-greymatter-7.syx

./synth_dexed/Synth_Dexed/tools/sysex2c.py voices/* > src/voices.h
