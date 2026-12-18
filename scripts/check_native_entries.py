#!/usr/bin/env python3
"""Check mandatory v2 entry envelope; SDK validator omits this check.
See SDK docs/ui-reference.md sections 4.4 and 4.5.
"""
import json
import pathlib
import sys

def validate(data):
    errors=[]
    count=0
    def visit(value,path):
        nonlocal count
        if isinstance(value,dict):
            if 'componentData' in value and 'bounds' in value:
                count+=1
                if value.get('version') != 2:
                    errors.append(f"{path}: expected entry version 2")
                else:
                    remap=value.get('handle remapping')
                    if not isinstance(remap,dict) or remap.get('version')!=1 or not isinstance(remap.get('map'),list):
                        errors.append(f"{path}: missing/invalid mandatory handle remapping ({value['componentData'].get('name')})")
                    elif any(not isinstance(m,dict) or not isinstance(m.get('key'),str) or not isinstance(m.get('value'),str) for m in remap['map']):
                        errors.append(f"{path}: invalid handle remapping map item")
            for key,child in value.items():
                visit(child,f"{path}/{key}")
        elif isinstance(value,list):
            for i,child in enumerate(value):
                visit(child,f"{path}/{i}")
    visit(data,'')
    return count,errors

if __name__=='__main__':
    p=pathlib.Path(sys.argv[1])
    count,errs=validate(json.loads(p.read_text()))
    if errs:
        print('\n'.join(errs),file=sys.stderr)
        print(f"FAIL: {len(errs)} errors in {count} entries",file=sys.stderr)
        sys.exit(1)
    print(f"PASS: all {count} component entries have the required v2 envelope and v1 handle remapping")
