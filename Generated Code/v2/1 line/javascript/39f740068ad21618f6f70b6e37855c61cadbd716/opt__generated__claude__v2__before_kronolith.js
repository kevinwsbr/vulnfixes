setEventText: function(div, event, opts)
{
    var calendar = event.calendar.split('|'),
        span = new Element('span'),
        time, end;
    opts = Object.extend({ time: false }, opts || {});

    div.update();
    if (event.ic) {
        div.insert(new Element('img', { src: event.ic, className: 'kronolithEventIcon' }));
    }
    if (opts.time && !event.al) {
        time = new Element('span', { className: 'kronolith-time' })
            .insert(event.start.toString(Kronolith.conf.time_format));
        if (!event.start.equals(event.end)) {
            end = event.end.clone();
            if (end.getHours() == 23 &&
                end.getMinutes() == 59 &&
                end.getSeconds() == 59) {
                end.add(1).second();
            }
            time.insert('-' + end.toString(Kronolith.conf.time_format));
        }
        div.insert(time).insert(' ');
    }
    div.insert(document.createTextNode(event.t));
    div.insert(span);
    if (event.a) {
        span.insert(' ')
            .insert(new Element('img', { src: Kronolith.conf.images.alarm.replace(/fff/, Kronolith.conf.calendars[calendar[0]][calendar[1]].fg.substr(1)), title: Kronolith.text.alarm + ' ' + event.a }));
    }
    if (event.r) {
        span.insert(' ')
            .insert(new Element('img', { src: Kronolith.conf.images.recur.replace(/fff/, Kronolith.conf.calendars[calendar[0]][calendar[1]].fg.substr(1)), title: Kronolith.text.recur[event.r] }));
    } else if (event.bid) {
        div.store('bid', event.bid);
        span.insert(' ')
            .insert(new Element('img', { src: Kronolith.conf.images.exception.replace(/fff/, Kronolith.conf.calendars[calendar[0]][calendar[1]].fg.substr(1)), title: Kronolith.text.recur.exception }));
    }
    return div;
}
