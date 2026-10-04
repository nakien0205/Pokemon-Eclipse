"""Continue the raised terrain wall beneath the extended backdrop."""
# Uses compose_exterior.py helpers.


def run():
    foundation=next(a for a in find('ST_VillageFoundation') if label(a)=='ST_VillageFoundation')
    move(foundation,1800,0,40,scale=(44,200,4))
    return {'foundation':transform(foundation)}
