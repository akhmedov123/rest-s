"""Exercise the actual calculator executable using standard input."""
import subprocess
import sys

cases = [
    ('45000\n15000\n120\n', '500.00'),
    ('0\n0\n1\n', '0.00'),
    ('0.01\n0\n2\n', '0.01'),
    ('1000000000000\n1000000000000\n1\n', '2000000000000.00'),
    ('1\n1\n0\n', None), ('1\n1\n1.5\n', None),
    ('-1\n2\n1\n', None), ('1.001\n1\n2\n', None),
    ('abc\n1\n1\n', None), ('\n', None), ('1\n2\n', None),
    ('9' * 5000 + '\n0\n1\n', None),
]
for i, (data, expected) in enumerate(cases, 1):
    proc = subprocess.run([sys.argv[1]], input=data, text=True,
                          capture_output=True, timeout=5)
    if expected is None:
        ok = proc.returncode == 1 and proc.stderr and 'CAC:' not in proc.stdout
    else:
        ok = proc.returncode == 0 and f'CAC: {expected} RUB' in proc.stdout
    if not ok:
        raise RuntimeError(f'Case {i}: {proc.stdout} {proc.stderr}')
print(f'{len(cases)} console cases passed')
