import sys
sys.path.insert(0,'BarcodeQuest-Zero')
from products import valid,category,lookup
assert valid('5449000000996')
assert not valid('5449000000997') and not valid('https://example.com') and not valid('1234')
for i,name in enumerate(('Coffee','Hamburger','Potato Chips','Soda','Milk','Toilet Paper','Hot Sauce','Banana')):
    assert category({'product_name':name})==i
assert category({'categories_tags':['en:potato-crisps']})==2
assert lookup('https://example.org') is None
print('Product classification and barcode validation OK')
