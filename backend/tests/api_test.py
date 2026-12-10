"""Run against a disposable test DB: python3 tests/api_test.py http://localhost:8080"""
import concurrent.futures
import json
import sys
import urllib.request
import urllib.error
import urllib.parse
import uuid
base = (sys.argv[1] if len(sys.argv)>1 else 'http://localhost:8080').rstrip('/') + '/api'
def call(method,path,body=None,expected=200):
    data=None if body is None else json.dumps(body).encode()
    req=urllib.request.Request(base+path,data=data,method=method,headers={'Content-Type':'application/json'})
    try:
        response=urllib.request.urlopen(req,timeout=15)
    except urllib.error.HTTPError as e:
        response=e
    with response:
        status=response.code; raw=response.read()
    assert status==expected,(method,path,status,raw,expected)
    return json.loads(raw) if raw else None
ids=[]
def product(name):
    p=call('POST','/products',{'name':name},201); ids.append(p['id']); return '/products/'+str(p['id'])
def op(path,t,q,expected=201,**kw):
    return call('POST',path+'/operations',dict(type=t,quantity=q,**kw),expected)
try:
    token=uuid.uuid4().hex[:8]
    p=product('Стол письменный '+token); other=product('Стул '+token)
    assert call('GET',p)['stock']==0
    op(p,'расход',1,400)
    income = op(p, 'income', 7)
    assert income['name'] and income['date']
    assert income['type'] == 'income'
    assert call('GET', p)['remains'] == 7

    before = call('GET', p)
    assert op(p, 'расход', 8, 400)['code'] == 'insufficient_stock'
    assert call('GET', p) == before

    for q in (0, -1, 1.5, 100001, 2**64-1):
        op(p, 'приход', q, 400)

    op(p, 'write_down', 5)
    assert call('GET', p)['stock'] == 2

    op(p, 'расход', 2)
    assert call('GET', p)['stock'] == 0

    move = op(p, 'moving', 1, targetStatus=3)

    assert move['type'] == 'moving'
    assert move['status'] == 3 and move['statusId'] == 3
    assert move['fromStatus'] == 1 and move['toStatus'] == 3

    product_after_move = call('GET', p)
    assert product_after_move['status'] == 3
    assert product_after_move['statusId'] == 3
    assert product_after_move['stock'] == 0

    assert move['id'] in [o['id'] for o in product_after_move['operations']]
    journal=call('GET','/operations'); assert journal==sorted(journal,key=lambda o:(o['createdAt'],o['id']),reverse=True)
    found=call('GET','/products?search='+urllib.parse.quote('стол'))
    assert ids[0] in [x['id'] for x in found] and ids[1] not in [x['id'] for x in found]
    assert call('GET','/products?search='+uuid.uuid4().hex)==[]
    for sort in ('name','stock'): call('GET','/products?sort='+sort)
    call('GET','/products/abc',expected=400)
    call('POST','/products',{'name':' '},400)
    call('POST','/products',{'name':'я'*201},400)
    product('я'*200)
    op(other,'приход',7)
    def race(_):
        try: op(other,'расход',5); return 201
        except AssertionError as e:
            assert e.args[0][2]==400,e
            assert json.loads(e.args[0][3])['code']=='insufficient_stock',e
            return 400
    with concurrent.futures.ThreadPoolExecutor(2) as pool: assert sorted(pool.map(race,range(2)))==[201,400]
    assert call('GET',other)['stock']==2
    call('GET','/statuses'); print('API checks passed')
finally:
    for i in ids: call('DELETE','/products/'+str(i),expected=204)
