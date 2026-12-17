"""Run against a local, disposable instance with the default demo users."""
import json
from urllib.request import Request, urlopen
from urllib.error import HTTPError

base = 'http://127.0.0.1:8080/api/v1.1/'
calc = 'works/calc-individual'
history = 'works/history-individual'

def call(path, body=None, token='', status=200):
    if isinstance(body, dict):
        body = json.dumps(body)
    data = body.encode() if body is not None else None
    req = Request(base + path, data, {'Content-Type':'application/json',
                                     'Authorization':'Bearer ' + token})
    try:
        r = urlopen(req, timeout=10)
    except HTTPError as e:
        r = e
    with r:
        obj = json.load(r)
        assert r.code == status, (path, r.code, obj)
        return obj

def login(name):
    return call('auth/login', dict(username=name, password=name))['token']

def sample(m=45000, s=15000, n=120):
    return dict(marketing_spend=m, sales_cost=s, new_customers=n)

user, admin, owner = map(login, ('user1','admin1','owner1'))
print('Login: user, admin, owner OK')
report = call('admin/run-tests', token=admin)
print('Server tests:', report['passed'], '/', report['total_tests'])
assert report['passed'] == 20
call('admin/run-tests', token=user, status=403)
call('admin/stats', token=user, status=403)
call('auth/users', token=owner)
call(calc, sample(), status=401)
call(history, status=401)
print('Access: 401, 403, owner list OK')
other = call(history, token=admin)
for body, total, expected in [
    (sample(),60000,500), (sample(0,0,1),0,0),
    (sample(100,0,3),100,33.33), (sample(0.01,0,2),0.01,0.01),
    (sample(0,1,1000000000),1,0),
    (sample(10**12,10**12,1),2*10**12,2*10**12),
    (sample(2.15,0.85,4),3,0.75)]:
    result = call(calc, body, user)
    assert result == dict(total_cost=total,cac=expected), result
    print('200', result)

before = call(history, token=user)
assert before[0]['result'] == result and before[0]['input'] == body
bad = [sample(n=0),sample(n=-1),sample(n=1.5),sample(n=True),
       sample(n=10**9+1),sample(-1),sample(s=-1),sample(0.001),
       sample('1'),sample(None),sample(10**12+0.01),{},'[]','{',
       '{"sales_cost":0,"sales_cost":1}',dict(sample(),extra=2),
       json.dumps(sample())+'!', '{"new_customers":01}',
       '{"marketing_spend":1e4}',sample(10**30)]
for i, body in enumerate(bad,1):
    error = call(calc, body, user, 400)['error']
    assert error and error != 'Request failed'
    print('%02d 400 %s' % (i,error))
assert before == call(history, token=user)
assert other == call(history, token=admin)
# Multi-channel contract, including escaped Russian names and ties.
def channel(name, m, s, n):
    return dict(name=name, **sample(m, s, n))

rows = [channel('Поиск',24000,6000,75),channel('Соцсети',15000,3000,30),
        channel('Рассылки',9000,3000,25)]
request = dict(channels=rows,planned_cac=500)
out = call(calc, request, user)
assert (out['total_cost'],out['new_customers'],out['cac']) == (60000,130,461.54)
assert out['deviation'] == -38.46 and out['planned_cac'] == 500
assert out['best_channels'] == ['Поиск'] and out['worst_channels'] == ['Соцсети']
assert [v['cac'] for v in out['channels']] == [400,600,480]
assert [v['deviation'] for v in out['channels']] == [-100,100,-20]
saved = call(history,token=user)[0]
assert saved['input'] == request and saved['result'] == out
tie = [channel('A',1,0,3),channel('B',0,1,3)]
out = call(calc,dict(channels=tie),user)
assert out['best_channels'] == out['worst_channels'] == ['A','B']
assert 'deviation' not in out and 'deviation' not in out['channels'][0]
out = call(calc,dict(channels=[channel('Z',0.01,0,2)],planned_cac=0),user)
assert out['deviation'] == 0.01
big = [channel(str(i),10**12,10**12,10**9) for i in range(32)]
out = call(calc,dict(channels=big),user)
assert (out['total_cost'],out['new_customers'],out['cac']) == (64*10**12,32*10**9,2000)
assert len(out['best_channels']) == 32
out = call(calc,dict(sample(),planned_cac=500),user)
assert out['deviation'] == 0
out = call(calc,dict(channels=[channel('X',0.01,0,2),channel('Y',0,0,1)]),user)
assert out['cac'] == 0
before = call(history,token=user)
invalid = [
    {'channels':[]}, {'channels':{}}, {'channels':[{}]},
    {'channels':[rows[0],rows[0]]}, {'channels':big+[rows[0]]},
    {'channels':[channel('',1,2,3)]}, {'channels':[channel(' A',1,2,3)]},
    {'channels':[channel('X'*61,1,2,3)]}, {'channels':[channel('A',1,2,0)]},
    {'channels':[channel('A',1,2,2.5)]}, {'channels':[channel('A',-1,2,3)]},
    dict(request,planned_cac=-1),dict(request,planned_cac=10**12+0.01),
    dict(request,planned_cac='500'),dict(request,marketing_spend=0),
    dict(request,extra=1),dict(channels=[dict(rows[0],extra=0)]),
    '{"channels":[{"name":"A","name":"B"}]}',
    '{"channels":[',dict(channels=[channel('A"B',1,2,3)])]
for body in invalid:
    assert call(calc,body,user,400)['error'] != 'Request failed'
assert before == call(history,token=user)
assert other == call(history,token=admin)
print('Extended API: 6 valid + 20 invalid cases passed')
call('auth/logout', {}, user)
call(history, token=user, status=401)
print('History isolation and logout OK')
print('CAC: 7 valid + 20 invalid cases passed')
