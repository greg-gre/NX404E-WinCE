#!/usr/bin/env python3
"""Fail-closed patch for the known ZCarlink wince_client/src/adb_usb.c API.
No automatic USB driver installation, registry mutation, deactivation, or ADB shell.
Requires exact function signatures; fails instead of silently patching unknown code.
"""
from pathlib import Path
import argparse, difflib, re, sys
p=argparse.ArgumentParser()
p.add_argument('source', help='Original wince_client/src/adb_usb.c')
p.add_argument('--output', default='adb_usb_NX404E_SAFE.c')
a=p.parse_args()
src=Path(a.source).read_text(encoding='utf-8')
if 'NX404E_SAFE_ADB_USB_PATCH_V1' in src:
 sys.exit('Already patched: refusing double application')
# These are the only entrypoints whose implementation is deliberately blocked.
functions = [
 ('int', 'adb_disable_foreign_drivers', 'void', 'ce_boot_log("NX404E SAFE: foreign driver removal blocked");\n    return 0;'),
 ('void', 'adb_restore_foreign_drivers', 'void', 'ce_boot_log("NX404E SAFE: foreign driver restoration not required (no changes)");\n    return;'),
 ('void', 'adb_unregister_vendor_keys', 'void', 'ce_boot_log("NX404E SAFE: registry cleanup blocked (no keys created)");\n    return;'),
 ('int', 'adb_ensure_driver_registered', 'int disable_foreign', '(void)disable_foreign;\n    adb_refresh_active_devices();\n    ce_boot_log("NX404E SAFE: driver installation, registry writes, DLL copy and activation blocked");\n    return -1;'),
 ('int', 'adb_usb_shell_exec', 'ADB_USB_CTX *ctx, const char *cmd', '(void)ctx; (void)cmd;\n    ce_boot_log("NX404E SAFE: ADB shell command blocked");\n    return -1;'),
 ('int', 'adb_usb_handshake', 'ADB_USB_CTX *ctx, HANDLE h_dev', '(void)ctx; (void)h_dev;\n    ce_boot_log("NX404E SAFE: ADB auth blocked until unique key is provisioned and audited");\n    return -1;'),
]
out=src
for ret,name,args,body in functions:
 pattern = r'(?m)^'+re.escape(ret)+r'\s+'+re.escape(name)+r'\s*\(\s*'+re.escape(args).replace(r'\ ',r'\s*')+r'\s*\)\s*\{'
 matches=list(re.finditer(pattern,out))
 if len(matches)!=1:
  sys.exit(f'ABORT: expected one exact signature for {name}, found {len(matches)}; source untouched')
 m=matches[0]
 # Insert early return; preserve original body for reference. Compiler may warn unreachable code.
 out=out[:m.end()]+'\n    /* NX404E_SAFE_ADB_USB_PATCH_V1: fail closed */\n    '+body+'\n'+out[m.end():]
# Write only after all signatures validated
Path(a.output).write_text(out,encoding='utf-8')
diff=''.join(difflib.unified_diff(src.splitlines(True),out.splitlines(True),fromfile='adb_usb.c',tofile='adb_usb_NX404E_SAFE.c'))
Path(str(a.output)+'.patch').write_text(diff,encoding='utf-8')
print(f'PATCHED: {a.output}; diff: {a.output}.patch; {len(functions)} guarded entrypoints')
