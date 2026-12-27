#!/usr/bin/env python3
"""Deterministically gzip the local-only dashboard into gateway flash assets."""
import gzip
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def asset_source(name):
    raw=(ROOT/'web'/name).read_bytes()
    preset_path=ROOT/'config/motion_calibration.json'
    if name=='app.js' and preset_path.exists():
        report=json.loads(preset_path.read_text())
        if not isinstance(report,dict) or report.get('format')!='BFCS-motion-calibration-v1' or not isinstance(report.get('robots'),list) or not 1<=len(report['robots'])<=4:
            raise ValueError('Invalid canonical motion calibration report')
        # This public report is embedded only at build time. Loading it into
        # browser profiles still requires an explicit administrator button press.
        # Keep strict mode as the program directive, ahead of the assignment.
        prelude="'use strict';\nwindow.BFCS_MOTION_PRESET="+json.dumps(report,ensure_ascii=True,separators=(',',':'))+";\n"
        raw=prelude.encode('utf-8')+raw
    return raw


def main():
    lines=['#pragma once','#include <stdint.h>','#include <stddef.h>','namespace assets {']
    for symbol,name in [('Index','index.html'),('Style','style.css'),('Script','app.js'),('Midi','midi.js'),('Thriller','assets/music/thriller.mid'),('I18n','i18n.js'),('LogoNavy','assets/xjtlu-navy.webp'),('LogoWhite','assets/xjtlu-white.webp'),('Robot','assets/beetlebot.webp'),('Qr','assets/control-qr.svg')]:
        raw=asset_source(name)
        data=raw if name.endswith('.webp') else gzip.compress(raw,compresslevel=9,mtime=0)
        lines.append(f'const uint8_t {symbol}[] = {{')
        for i in range(0,len(data),24): lines.append(','.join(str(b) for b in data[i:i+24])+',')
        lines += ['};',f'constexpr size_t {symbol}Size=sizeof({symbol});']
        print(f'{name}: {len(data)} embedded bytes')
    data=gzip.compress(asset_source('ota.js'),compresslevel=9,mtime=0)
    lines += ['const uint8_t Ota[] = {', ','.join(str(b) for b in data), '};', 'constexpr size_t OtaSize=sizeof(Ota);']
    lines.append('}')
    (ROOT/'gateway/BFCS_Gateway/WebAssets.h').write_text('\n'.join(lines)+'\n')


if __name__=='__main__':
    main()
