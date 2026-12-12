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
    code = code[:pos] + ('\n        nasbridge_smb_phase(smb2_get_opaque(smb2), status ? "share denied/error" : "share accepted");' if name == 'tree_connect_cb' else '\n        nasbridge_smb_phase(smb2_get_opaque(smb2), "' + label + '");') + code[pos:]
for command,label in [('negotiate','dialect negotiation'), ('session_setup','session setup'), ('tree_connect','share access')]:
    marker = 'pdu = smb2_cmd_' + command + '_async(smb2,'
    assert code.count(marker) == 1
    code = code.replace(marker, 'nasbridge_smb_phase(smb2_get_opaque(smb2), "'+label+'");\n        ' + marker)
source.write_text(code)

# The client may consume a full reply then wait for another packet before
# returning to the caller. Guard even partial reads on blocking sockets.
socket = root / "lib/socket.c"
code = socket.read_text()
marker = "        rc = readv(smb2->fd, (struct iovec*) iov, iovcnt);"
assert code.count(marker) == 1
code = code.replace(marker, """#ifdef NASBRIDGE_TEST_BLOCKING
        int flags = fcntl(smb2->fd, F_GETFL, 0);
        if (flags < 0 || fcntl(smb2->fd, F_SETFL, flags & ~O_NONBLOCK) < 0)
                return -1;
#endif
        struct pollfd readable = {smb2->fd, POLLIN, 0};
        int ready = poll(&readable, 1, 0);
        if (ready < 0) return -1;
        if (ready == 0) { errno = EAGAIN; return -1; }
        if (!(readable.revents & POLLIN)) { errno = ECONNRESET; return -1; }
""" + marker)
marker = "        count = smb2_read_data(smb2, smb2_readv_from_socket, 0);"
assert code.count(marker) == 1
code = code.replace(marker, marker + """
                /* Yield after one complete chain. The next poll will signal
                 * any queued messages, including unsolicited ones. */
                if (count == 0) return 0;""")
socket.write_text(code)
