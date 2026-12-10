"""Summarize passive drawer observations. Counts are callbacks, not visible pixels."""
import argparse
import json
from pathlib import Path

def summarize(text):
    if len(text.encode('utf-8')) > 8*1024*1024:
        raise ValueError('Trace exceeds 8 MiB input limit')
    rows=[json.loads(line) for line in text.splitlines() if line.strip()]
    if not rows or rows[0].get('schema') not in {'rmgxr-inspector-1','rmgxr-inspector-2'}:
        raise ValueError('Unknown inspector schema')
    frame=rows[0]['frame'];metadata={};outcomes={};duplicates=0
    for row in rows[1:]:
        if 'draw' not in row:continue
        if row.get('frame',frame)!=frame:raise ValueError('Mixed frame identities')
        table=outcomes if row.get('kind')=='route-outcome' else metadata
        if row['draw'] in table:duplicates+=1
        table[row['draw']]=row
    counts=dict(source_only=0,both_eyes=0,left_only=0,right_only=0,hud=0,
                eyes_and_hud=0,no_callbacks=0,invalid_backdrop_domain=0)
    for row in outcomes.values():
        c=row['callback_counts'];left=c['left_eye']>0;right=c['right_eye']>0;hud=c['hud']>0
        counts['source_only']+=bool(c['source'] and not(left or right or hud or c['other']))
        counts['both_eyes']+=left and right;counts['left_only']+=left and not right
        counts['right_only']+=right and not left;counts['hud']+=hud
        counts['eyes_and_hud']+=hud and (left or right)
        counts['no_callbacks']+=not any(c.values())
        counts['invalid_backdrop_domain']+=2 in row.get('backdrop_cover_state',[])
    footer=rows[-1] if rows[-1].get('end') is True else None
    return dict(schema=rows[0]['schema'],frame=frame,metadata_records=len(metadata),
                route_outcomes=len(outcomes),missing_outcomes=len(metadata.keys()-outcomes.keys()),
                orphan_outcomes=len(outcomes.keys()-metadata.keys()),duplicate_record_ids=duplicates,
                footer_present=footer is not None,truncated=None if footer is None else footer['truncated'],
                counts=counts,meaning='Callback destinations only; source may be staging/offscreen. No GPU pixel or OpenXR visibility proof.')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('trace',type=Path)
    args=parser.parse_args()
    if args.trace.stat().st_size>8*1024*1024:parser.error('Trace exceeds 8 MiB')
    try:print(json.dumps(summarize(args.trace.read_text(encoding='utf-8')),indent=2))
    except (ValueError,KeyError,TypeError) as error:parser.error(str(error))
