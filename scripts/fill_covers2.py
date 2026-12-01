#!/usr/bin/env python3
import sqlite3, json, urllib.request, urllib.parse, sys, time

db = sqlite3.connect('/home/ice/projects/WatchTime/watch_time.db')
cur = db.execute("SELECT id, title, type FROM media WHERE (cover IS NULL OR cover = '') AND status='completed' ORDER BY id")
items = cur.fetchall()
print(f"已完成条目中 {len(items)} 条无封面", flush=True)

title_map = {
    '沉默的真相': 'The Long Night', '甄嬛传': 'Empresses in the Palace',
    '欢乐喜剧人': '', '魔王的女儿太温柔了': '',
    '17.3 关于性': '17.3 About a Sex', '送你一朵小红花': 'A Little Red Flower',
    '鬼灭之刃剧场版': 'Demon Slayer Mugen Train',
    '夏洛特烦恼': 'Goodbye Mr Loser', '大鱼海棠': 'Big Fish and Begonia',
    '快把我哥带走': 'Go Brother', '头脑特工队': 'Inside Out',
    '夏日重现': 'Summer Time Rendering', '工作细胞': 'Cells at Work',
    '他人即地狱': 'Strangers from Hell',
    '乐高幻影忍者': 'LEGO Ninjago', '怪诞小镇': 'Gravity Falls',
    '怪奇物语': 'Stranger Things', '功夫': 'Kung Fu Hustle',
    '恶缘': 'Evil Connections',
}

filled = 0
for id, title, typ in items:
    search = title_map.get(title, title)
    if not search:
        continue
    try:
        url = f'http://localhost:5555/api/media/auto-fill?title={urllib.parse.quote(search)}'
        resp = urllib.request.urlopen(url, timeout=8)
        data = json.loads(resp.read())
        cover = data.get('cover')
        if cover:
            db.execute("UPDATE media SET cover=? WHERE id=?", (cover, id))
            filled += 1
            print(f'  [{filled}] {title} → cover set', flush=True)
    except Exception as e:
        pass
    time.sleep(0.2)

db.commit()
db.close()
print(f'\n共填充 {filled} 条封面', flush=True)
