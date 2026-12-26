"""Opt-in Open Food Facts matches. No barcode history, only seed-to-costume pairs."""
import json, queue, threading, time, urllib.request, re

def valid(code):
    if len(code) not in (8,12,13,14) or not code.isascii() or not code.isdigit():
        return False
    return len(set(code))>1 and sum(int(x)*(3 if i%2 else 1) for i,x in enumerate(code[::-1]))%10==0

def category(product):
    tags=' '.join(product.get('categories_tags') or [])
    name=product.get('product_name') or ''
    rules=[(6,r'hot sauce|chilli sauce|chili sauce|sriracha|tabasco'),
           (2,r'crisps?|potato chips?|tortilla chips?|corn chips?'),
           (0,r'coffee|coffees|espresso|cappuccino|latte'),
           (1,r'burgers?|hamburgers?|cheeseburgers?'),
           (3,r'sodas?|cola|carbonated drinks|soft drinks|energy drinks|lemonades?'),
           (5,r'toilet paper|toilet rolls?'),(7,r'bananas?'),(4,r'milks?|milkshakes?')]
    for line in [tags,name]:
        for kind,pattern in rules:
            if re.search(r'\b(?:'+pattern+r')\b',line.lower().replace('-',' ')):
                return kind
    return None

def lookup(code):
    if not valid(code):return None
    url='https://world.openfoodfacts.org/api/v2/product/'+code+'.json?fields=categories_tags,product_name'
    req=urllib.request.Request(url,headers={'User-Agent':'BarcodeQuest/1.0 (https://github.com/Revolution81/Cardputer-BarcodeQuest)'})
    with urllib.request.urlopen(req,timeout=3) as f:
        return category(json.loads(f.read(65536)).get('product') or {})

class Matches:
    def __init__(self,game,cache):
        self.game=game
        self.cache=cache
        self.results=queue.SimpleQueue()
        self.active=False
        self.last=-10
        for seed,kind in cache.items():
            game.applyMatch(int(seed),kind)

    def fetch(self,seed,code):
        try:kind=lookup(code)
        except (OSError,ValueError,AttributeError,TypeError):kind=None
        self.results.put((seed,kind))

    def poll(self):
        g=self.game
        seed=g.takeSeed()
        if seed and g.onlineMode()==1 and str(seed) not in self.cache and not self.active and time.monotonic()-self.last>=4:
            code=g.pendingGtin().decode('ascii')
            if valid(code):
                self.last=time.monotonic()
                self.active=True
                threading.Thread(target=self.fetch,args=(seed,code),daemon=True).start()
        if self.results.empty():return False
        seed,kind=self.results.get()
        self.active=False
        if kind is None or g.onlineMode()!=1:return False
        if len(self.cache)>=128:del self.cache[next(iter(self.cache))]
        self.cache[str(seed)]=kind
        g.applyMatch(seed,kind)
        return True
