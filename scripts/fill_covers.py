#!/usr/bin/env python3
"""Batch fill cover images via TVMaze API"""
import sqlite3, json, urllib.request, urllib.parse, sys, time

db = sqlite3.connect('/home/ice/projects/WatchTime/watch_time.db')
cur = db.execute("SELECT id, title, type FROM media WHERE (cover IS NULL OR cover = '') AND status != 'completed' ORDER BY id")
items = cur.fetchall()
print(f"共 {len(items)} 条无封面", flush=True)

title_map = {
    '行尸走肉': 'The Walking Dead', '绝命毒师': 'Breaking Bad',
    '怪奇物语': 'Stranger Things', '进击的巨人': 'Attack on Titan',
    '间谍过家家': 'Spy x Family', '东京喰种': 'Tokyo Ghoul',
    '死亡笔记': 'Death Note', '瑞克和莫蒂': 'Rick and Morty',
    '夏目友人帐': 'Natsume Yujincho', '千与千寻': 'Spirited Away',
    '龙猫': 'My Neighbor Totoro', '楚门的世界': 'The Truman Show',
    '盗梦空间': 'Inception', '怦然心动': 'Flipped',
    '猫鼠游戏': 'Catch Me If You Can', '功夫': 'Kung Fu Hustle',
    '头脑特工队': 'Inside Out', '土拨鼠之日': 'Groundhog Day',
    '海蒂和爷爷': 'Heidi', '恐怖游轮': 'Triangle',
    '帕丁顿熊': 'Paddington', '加勒比海盗': 'Pirates of the Caribbean',
    '哈利波特': 'Harry Potter', '小丑回魂': 'IT',
    '星期三': 'Wednesday', '小谢尔顿': 'Young Sheldon',
    '熊家餐馆': 'The Bear', '猎魔人': 'The Witcher',
    '去他妈的世界': 'The End of the F***ing World', '汉尼拔': 'Hannibal',
    '超感猎杀': 'Sense8', '黑袍纠察队': 'The Boys',
    '校园之外': 'Outer Banks', '鱿鱼游戏': 'Squid Game',
    '黑暗荣耀': 'The Glory', '请回答1988': 'Reply 1988',
    '秘密森林': 'Stranger', '恶之花': 'Flower of Evil',
    '我的大叔': 'My Mister', '机智医生生活': 'Hospital Playlist',
    '超异能族': 'Moving', '模范出租车': 'Taxi Driver',
    '信号': 'Signal', '金秘书为何那样': 'What is Wrong with Secretary Kim',
    '王国': 'Kingdom', '那年,我们的夏天': 'Our Beloved Summer',
    '僵尸校园': 'All of Us Are Dead', '甜蜜家园': 'Sweet Home',
    '海岸村恰恰恰': 'Hometown Cha Cha Cha', '窥探': 'Mouse',
    '心里的声音': 'The Sound of Your Heart', '暗黑': 'Dark',
    '重启人生': 'Brush Up Life', '非自然死亡': 'Unnatural',
    '半之半': 'Half of a Half', '闪烁的西瓜': 'Twinkling Watermelon',
    '当你沉睡时': 'While You Were Sleeping',
    '鬼灭之刃剧场版': 'Demon Slayer Mugen Train',
    '乐高幻影忍者': 'LEGO Ninjago', '怪诞小镇': 'Gravity Falls',
    '夏日重现': 'Summer Time Rendering', '工作细胞': 'Cells at Work',
    '弹丸论破': 'Danganronpa', '男子高中生的日常': 'Daily Lives of High School Boys',
    '从零开始的异世界生活': 'Re Zero', '只有我不存在的城市': 'Erased',
    '石纪元': 'Dr Stone', '孤独摇滚': 'Bocchi the Rock',
    '咒术回战': 'Jujutsu Kaisen', '葬送的芙莉莲': 'Frieren',
    '怪兽8号': 'Kaiju No 8', '链锯人': 'Chainsaw Man',
    '我独自升级': 'Solo Leveling', '命运石之门': 'Steins Gate',
    '86不存在的战区': '86 Eighty Six', '干物妹！小埋': 'Himouto Umaru Chan',
    '玉子爱情故事': 'Tamako Love Story', '未闻花名': 'Anohana',
    '咱们裸熊': 'We Bare Bears', '探险活宝': 'Adventure Time',
    '希尔达': 'Hilda', '花园墙外': 'Over the Garden Wall',
    '星蝶公主': 'Star vs the Forces of Evil', '猫头鹰魔法社': 'The Owl House',
    '奇幻沼泽': 'Amphibia', '爱，死亡和机器人': 'Love Death and Robots',
    '我们的父辈': 'Our Fathers', 'Running Man': 'Running Man',
}

filled = 0
for id, title, typ in items:
    search = title_map.get(title, title)
    if search in ['Running Man']:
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
