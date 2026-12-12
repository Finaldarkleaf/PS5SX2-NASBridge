# Apply PS5-specific socket settings and stage diagnostics to the pinned client.
from pathlib import Path
import sys

root = Path(sys.argv[1])
source = root / "lib/libsmb2.c"
code = source.read_text()
code = 'extern void nasbridge_smb_phase(void *, const char *);\n' + code
for name, label in [('connect_cb','TCP connect result'), ('negotiate_cb','SMB negotiate result'),
                    ('session_setup_cb','session reply'), ('tree_connect_cb','share reply')]:
    start = code.index('\n' + name + '(')
    pos = code.index('\n{', start) + 2
    code = code[:pos] + '\n        nasbridge_smb_phase(smb2_get_opaque(smb2), "' + label + '");' + code[pos:]
for command,label in [('negotiate','dialect negotiation'), ('session_setup','session setup'), ('tree_connect','share access')]:
    marker = 'pdu = smb2_cmd_' + command + '_async(smb2,'
    assert code.count(marker) == 1
    code = code.replace(marker, 'nasbridge_smb_phase(smb2_get_opaque(smb2), "'+label+'");\n        ' + marker)
source.write_text(code)
