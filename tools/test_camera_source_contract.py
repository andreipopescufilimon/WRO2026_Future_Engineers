#!/usr/bin/env python3
"""Regression contract for the V4.1 camera source. No camera hardware is used."""
import argparse
import ast
import csv
import hashlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'src/camera.py'


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', default='docs/validation/camera_source_contract.csv')
    args = parser.parse_args()
    raw = SOURCE.read_bytes()
    tree = ast.parse(raw, filename=str(SOURCE))
    ns = {'img_w': 320, 'img_h': 240}
    names = {'clamp', 'opposite_color', 'is_side_clipped', 'classify_sign_ratio',
             'reset_surprise_state', 'invalidate_side_partial', 'update_surprise_state',
             'get_cube_distance_data'}
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name):
            try:
                ns[node.targets[0].id] = ast.literal_eval(node.value)
            except (ValueError, TypeError):
                pass
    functions = [n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name in names]
    assert {n.name for n in functions} == names
    exec(compile(ast.fix_missing_locations(ast.Module(body=functions, type_ignores=[])), str(SOURCE), 'exec'), ns)

    class Blob:
        def __init__(self, x, y, w, h):
            self.x, self.y, self.w, self.h = x, y, w, h
            self.area, self.density = w*h, 0.9
            self.cx, self.cy = x+w//2, y+h//2

    rows = []
    digest = hashlib.sha256(raw).hexdigest()
    def check(case, inputs, expected, actual):
        result = 'PASS' if expected == actual else 'FAIL'
        rows.append([case, inputs, str(expected), str(actual), result, 'SOFTWARE_VALIDATION',
                     'EXECUTED_SOFTWARE_TEST', digest,
                     'Isolated source function with synthetic input; no camera image or physical trial'])

    def state():
        return (ns['surprise_height_mm'], ns['surprise_effective_color'], ns['surprise_ratio_source'])

    # Explicit expected results, independent of the source's actual constants.
    # A threshold regression must fail rather than silently moving the test boundary.
    for color in ('R', 'G'):
        opposite = 'G' if color == 'R' else 'R'
        for ratio, height in [(0.60,50),(0.65,50),(0.8,50),(1,50),(1.19,50),
                              (1.20,100),(1.5,100),(1.99,100),(2.0,100),(2.05,100),
                              (2.48,100),(2.484,100),(2.485,150),(2.486,150),(2.49,150),
                              (2.92,150),(4.0,150)]:
            check(f'RATIO-{color}-{ratio}',f'ratio={ratio}; color={color}',
                  (height,color if height==100 else opposite),ns['classify_sign_ratio'](ratio,color))
        for x, expected in [(6,True),(7,False),(280,False),(294,True)]:
            check(f'EDGE-{color}-{x}',f'x={x}; width=20',expected,ns['is_side_clipped'](Blob(x,30,20,40)))
        ns['reset_surprise_state']()
        ns['update_surprise_state'](Blob(100,40,40,82),color)
        check(f'FULL-100-{color}','complete box 82/40=2.05, FAR',(100,color,'FULL'),state())
        ns['update_surprise_state'](Blob(100,130,20,40),color,Blob(100,130,20,40))
        check(f'LOCK-{color}','known 100 mm followed by RAW CLOSE',(100,color,'LOCKED CLOSE'),state())
        ns['update_surprise_state'](Blob(0,130,20,40),color)
        check(f'INVALIDATE-{color}','side cropped after lock',(None,None,'SIDE PARTIAL'),state())
        ns['reset_surprise_state']()
        ns['update_surprise_state'](Blob(100,0,20,40),color)
        check(f'TOP-FAR-{color}','top clipped, FAR, sides visible',(150,opposite,'TOP FAR 150'),state())
        ns['reset_surprise_state']()
        ns['update_surprise_state'](Blob(100,0,80,180),color)
        check(f'TOP-CLOSE-{color}','first observation top clipped, CLOSE',(None,None,'CLOSE ?'),state())
        ns['reset_surprise_state']()
        ns['update_surprise_state'](Blob(100,40,20,30),color,Blob(0,130,20,40))
        check(f'FOLLOW-EDGE-{color}','SIGN visible, FOLLOW cropped',(None,None,'SIDE PARTIAL'),state())
        ns['reset_surprise_state']()
        ns['update_surprise_state'](Blob(100,40,25,73),color)
        check(f'FULL-150-{color}','complete box 73/25=2.92, FAR',(150,opposite,'FULL'),state())
        ns['reset_surprise_state']()
        ns['update_surprise_state'](Blob(100,40,40,40),color)
        check(f'FULL-50-{color}','complete box 40/40=1.00, FAR',(50,opposite,'FULL'),state())
    for bottom, expected in [(169,False),(170,True),(171,True)]:
        check(f'CLOSE-{bottom}',f'box bottom={bottom}',expected,ns['get_cube_distance_data'](Blob(100,bottom-40,20,40))[2])
    for v, expected in [(-0.5,-0.35),(0,0),(0.5,0.35)]:
        check(f'CLAMP-{v}',f'{v}; limits +/-0.35',expected,ns['clamp'](v,-0.35,0.35))
    out=Path(args.output)
    if not out.is_absolute(): out=ROOT/out
    out.parent.mkdir(parents=True,exist_ok=True)
    with out.open('w',newline='',encoding='utf-8') as f:
        writer=csv.writer(f)
        writer.writerow(['case_id','input','expected','actual','result','evidence_type','provenance','camera_sha256','scope'])
        writer.writerows(rows)
    for row in rows:
        print(row[0],row[4],row[1])
    passed=sum(row[4]=='PASS' for row in rows)
    print(f'{passed}/{len(rows)} source-only checks passed; {out}')
    return 0 if passed==len(rows) else 1

if __name__=='__main__':
    raise SystemExit(main())
