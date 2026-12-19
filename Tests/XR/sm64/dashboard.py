"""Offline HTML view of one paired camera sweep."""
from html import escape
from itertools import groupby


def timeline(samples):
    if not samples:
        return ''
    blocks = []
    for active, group in groupby(samples, key=lambda pair: pair[1]):
        chunk = list(group)
        tooltip = f'VI {chunk[0][0]}–{chunk[-1][0]} · {len(chunk)} frames'
        css = 'ok' if active else 'off'
        blocks.append(f'<i class="{css}" style="flex:{len(chunk)}" title="{tooltip}"></i>')
    return '<div dir="ltr" class="timeline">' + ''.join(blocks) + '</div>'


def render(meta, results, timelines):
    mode = {'rotation': 'تثبيت الدوران فقط', 'yaw': 'متابعة الدوران الأفقي وتثبيت الميل'}.get(
        meta.get('lock'), 'تثبيت المكان والدوران')
    reference = ('ثبات الميل ومتابعة هدف الكاميرا ولفّها الأفقي'
                 if meta.get('lock') == 'yaw' else 'مرجع ثابت')
    labels = {'Stable': ('ok', 'ثابت في المسار'),
              'No lock signal': ('off', 'غاب التثبيت'),
              'Intermittent': ('gap', 'تثبيت متقطّع')}
    counts = dict(ok=0, off=0, gap=0, check=0)
    body = []
    for item in results:
        state = item['status']
        group, label = labels.get(state, ('check', 'يحتاج مراجعة'))
        counts[group] += 1
        summary = item.get('reason', state)
        if item.get('missing_vi_ranges'):
            summary += ' · Missing VIs ' + item['missing_vi_ranges']
        if item.get('max_position_error') not in ('', None):
            summary += f" · Max camera error {item['max_position_error']} units / {item['max_direction_error_deg']}°"
        if 'max_yaw_error_deg' in item:
            summary += (f" · Yaw error {item['max_yaw_error_deg']}° · Pitch variation {item['pitch_span_deg']}°"
                        f" · Roll {item['max_roll_deg']}° · Focus error {item['max_focus_error']} units"
                        f" · Lost framing in {item['lost_framing']} frames")

        def ratio(k, total):
            return f"{item[k]} / {item[total]}" if total in item else '—'

        turn = f"{item['camera_turn_deg']:.1f}°" if 'camera_turn_deg' in item else '—'
        body.append(f"""<tr data-group="{group}" title="{escape(summary)}">
        <th scope="row" dir="ltr">{escape(item['name'])} <small>#{item['stage']:02d}</small></th>
        <td><span class="{group}">{label}</span></td>
        <td dir="ltr">{ratio('locked','frames')}{timeline(timelines.get(item['stage']))}</td>
        <td dir="ltr">{ratio('identical_both_eyes','paired')}</td>
        <td>{item.get('longest_gap','—')}</td><td dir="ltr">{turn}</td></tr>""")
    filters = [('all', 'كل المراحل', len(results)), ('ok', 'ثابت', counts['ok']),
               ('gap', 'متقطّع', counts['gap']), ('off', 'غائب', counts['off']),
               ('check', 'للمراجعة', counts['check'])]
    controls = ''.join(f'<button class="{group}" data-key="{group}" aria-pressed="{str(group=="all").lower()}">{title} <b>{n}</b></button>'
                       for group, title, n in filters if n)
    return """<!doctype html><html lang="ar" dir="rtl"><meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>XRM64 • SM64 • اختبار ثبات الكاميرا</title>
    <style>
    :root{color-scheme:dark;--ink:#edf3fc;--muted:#afbed1;--line:#283649}
    *{box-sizing:border-box}body{background:#0a101b;color:var(--ink);margin:0;font:16px/1.7 'Segoe UI',Tahoma,sans-serif}
    main{max-width:1140px;padding:36px 20px;margin:auto}header{display:flex;align-items:center;justify-content:space-between;gap:10px;
    color:#5eead4;letter-spacing:1.8px;font-weight:700;font-size:13px}small,footer{color:var(--muted);font-weight:400}
    h1{font-size:clamp(24px,4vw,36px);margin:14px 0 3px}p{color:var(--muted);max-width:870px;margin:4px 0 20px}
    nav{display:flex;gap:9px;flex-wrap:wrap;margin:24px 0 15px}
    button{border:1px solid #344459;border-radius:9px;background:#131e30;cursor:pointer;color:var(--ink);padding:7px 15px;font:inherit}
    button[aria-pressed=true],button:hover{border-color:currentColor;background:#23334c}
    button b{margin-right:8px}section{overflow:auto;border:1px solid var(--line);border-radius:13px;background:#101a2a}
    table{width:100%;border-collapse:collapse;min-width:790px;font-size:15px;text-align:center;font-variant-numeric:tabular-nums}
    th,td{padding:11px 12px;border-bottom:1px solid var(--line);white-space:nowrap}
    thead{color:var(--muted);background:#192539}th:first-child{text-align:left;padding-left:18px}
    tr:hover{background:#1b2a40}small{font-size:12px;margin-inline:6px}
    .off{color:#ff9ca2}.ok{color:#68e8c5}.gap{color:#ffd077}.check{color:#bdbaff}
    .timeline{display:flex;width:134px;margin:6px auto 0;border-radius:3px;overflow:hidden}
    .timeline i{height:6px;background:currentColor}
    td span{font-weight:600}details{margin:22px 0}summary{cursor:pointer;font-weight:600}
    footer{font-size:13px;word-break:break-all}a{color:#8edbff}li{margin:.4em 0}
    </style><main><header dir="ltr">XRM64 &nbsp; / &nbsp; SM64 · US <small>TABLETOP &nbsp; / &nbsp; MR</small></header>
    <h1>""" + mode + """ أثناء حركة ماريو</h1>
    <p>اختبار من مدخل كل مرحلة. بنقارن الوضع ده بالكاميرا العادية بنفس أوامر الحركة.
    المقارنة بتستخدم صور العينين من المحاكي مع نظارة افتراضية ثابتة.</p>
    <nav aria-label="فلتر النتائج">""" + controls + """</nav>
    <p>اقرأ الشريط من الشمال لليمين. <span class="ok">الأخضر للتثبيت</span> و<span class="off">الأحمر للانقطاع</span>. مرّر المؤشر على أي جزء عشان تشوف توقيته.</p>
    <section><table><thead><tr><th>المرحلة</th><th>النتيجة</th><th>فريمات التثبيت</th>
    <th>تطابق العينين مع العادي</th><th>أطول انقطاع</th><th>دوران كاميرا اللعبة</th></tr></thead>
    <tbody>""" + ''.join(body) + """</tbody></table></section>
    <details open><summary>قراءة النتائج</summary><ul>
    <li>فريمات التثبيت هي عدد الفريمات اللي فيها المحاكي أعلن عن تثبيت الكاميرا، من إجمالي فريمات اللعب اللي اتقاست.</li>
    <li>التطابق مع العادي معناه إن بصمة ألوان كل عين مطابقة لنفس العين والتثبيت مقفول، في نفس وضع ماريو وكاميرا اللعبة. ارتفاع التطابق مع غياب التثبيت علامة على المشكلة.</li>
    <li>أطول انقطاع محسوب بعدد فريمات اللعب المتتالية. الدوران هو أقصى تغيّر في اتجاه كاميرا اللعبة الأصلية من بداية القياس، قبل تصحيح المحاكي.</li>
    <li>النتيجة الثابتة بتتطلب """ + reference + """، وحركة فعلية، وتوافق الكاميرا مع بيانات اللعبة، واختلاف الصورتين عن الوضع العادي في ٩٠٪ على الأقل من المقارنات.</li>
    <li>الاختبار بيغطي مسار قصير في أول منطقة من كل مرحلة. بقية الغرف والنجوم وتجربة النظارة الفعلية خارج نطاقه.</li>
    </ul></details><footer dir="ltr">""" + escape(meta['started']) + ' · <a href="results.csv">CSV</a> · <a href="results.json">JSON</a> · <a href="run.json">Run details</a>' + """
    </footer></main><script>
    document.querySelectorAll('nav button').forEach(button=>button.addEventListener('click',()=>{
      document.querySelectorAll('nav button').forEach(item=>item.setAttribute('aria-pressed',item===button?'true':'false'));
      document.querySelectorAll('tbody tr').forEach(row=>row.hidden=button.dataset.key!=='all'&&row.dataset.group!==button.dataset.key);
    }));
    </script></html>"""
