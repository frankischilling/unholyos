// Cal.HC
// Calendars for the UnholyOS prompt with the British reform of 1752.

U8 *cal_month_names[12]={"January","February","March","April","May","June",
    "July","August","September","October","November","December"};
I64 cal_month_lengths[12]={31,28,31,30,31,30,31,31,30,31,30,31};
U8 *(*cal_prev_getstr2)(I64 flags);
Bool cal_installed=FALSE;

I64 CalMonthDays(I64 month,I64 year)
{
    if (month==2 && !(year%4) && (year<=1752 || year%100 || !(year%400)))
        return 29;
    return cal_month_lengths[month-1];
}

I64 CalFirstWeekday(I64 month,I64 year)
{
    I64 previous=year-1;
    I64 days=365*previous+previous/4;
    I64 i;

    // January 1, year 1 was Saturday in Julian dating, Monday in Gregorian.
    if (year<1752 || (year==1752 && month<=9))
        days+=6;
    else
        days+=1-previous/100+previous/400;
    for (i=1;i<month;i++)
        days+=CalMonthDays(i,year);
    return days%7;
}

U0 CalPrintGroup(I64 first,I64 count,Bool monday)
{
    U8 row[65],title[24],*weekdays="Su Mo Tu We Th Fr Sa";
    I64 offset[3],days[3],skipped[3];
    I64 width=count*22-2,week_start=0,weeks=0;
    I64 panel,year,month,len,rows,week,col,day,pos;

    if (monday) {
        week_start=1;
        weekdays="Mo Tu We Th Fr Sa Su";
    }

    MemSet(row,' ',width);
    row[width]=0;
    for (panel=0;panel<count;panel++) {
        year=(first+panel)/12+1;
        month=(first+panel)%12+1;
        offset[panel]=(CalFirstWeekday(month,year)+7-week_start)%7;
        skipped[panel]=0;
        if (month==9 && year==1752)
            skipped[panel]=11;
        days[panel]=CalMonthDays(month,year)-skipped[panel];
        rows=(offset[panel]+days[panel]+6)/7;
        if (rows>weeks)
            weeks=rows;
        StrPrint(title,"%s %d",cal_month_names[month-1],year);
        len=StrLen(title);
        MemCpy(row+panel*22+(20-len)/2,title,len);
    }
    "%s\n",row;

    for (panel=0;panel<count;panel++)
        MemCpy(row+panel*22,weekdays,20);
    "%s\n",row;

    for (week=0;week<weeks;week++) {
        MemSet(row,' ',width);
        for (panel=0;panel<count;panel++)
            for (col=0;col<7;col++) {
                day=week*7+col-offset[panel]+1;
                if (day>0 && day<=days[panel]) {
                    // September 2 was followed by September 14.
                    if (day>2)
                        day+=skipped[panel];
                    pos=panel*22+col*3;
                    if (day>=10)
                        row[pos]='0'+day/10;
                    row[pos+1]='0'+day%10;
                }
            }
        "%s\n",row;
    }
}

public U0 CalUsage(Bool invalid=FALSE)
{
    if (invalid)
        "Invalid calendar arguments. Use month 1-12 and year 1-9999.\n";
    "Usage: cal [-m|-s] [-3|-y] [[month] year]\n"
    "  -m  Start weeks on Monday\n"
    "  -s  Start weeks on Sunday\n"
    "  -3  Show the previous, selected, and next month\n"
    "  -y  Show the whole year\n";
}

public U0 Cal(I64 month=0,I64 year=0,I64 span=1,Bool monday=FALSE)
{
    CDateStruct today;
    I64 first,limit,columns,count;

    if (!month || !year) {
        Date2Struct(&today,Now+local_time_offset);
        if (!month)
            month=today.mon;
        if (!year)
            year=today.year;
    }
    if (month<1 || month>12 || year<1 || year>9999 ||
        (span!=1 && span!=3 && span!=12)) {
        CalUsage(TRUE);
        return;
    }

    first=(year-1)*12+month-1;
    if (span==12)
        first=(year-1)*12;
    if (span==3)
        first--;
    limit=first+span;
    if (first<0)
        first=0;
    if (limit>12*9999)
        limit=12*9999;

    columns=(Fs->win_width+2)/22;
    if (columns<1)
        columns=1;
    if (columns>3)
        columns=3;
    while (first<limit) {
        count=limit-first;
        if (count>columns)
            count=columns;
        CalPrintGroup(first,count,monday);
        first+=count;
        if (first<limit)
            "\n";
    }
}

Bool CalSpace(U8 ch)
{
    return ch==' ' || ch=='\t' || ch=='\r' || ch=='\n';
}

U8 *CalExpand(U8 *p)
{
    U8 *end,*digit;
    I64 args[2],count=0,month=0,year=0,span=1,value,len;
    Bool monday=FALSE;

    while (CalSpace(*p))
        p++;
    if (StrNCmp(p,"cal",3) || (p[3] && !CalSpace(p[3])))
        return NULL;

    p+=3;
    while (*p) {
        while (CalSpace(*p))
            p++;
        if (!*p)
            break;
        end=p;
        while (*end && !CalSpace(*end))
            end++;
        len=end-p;
        if ((len==6 && !StrNCmp(p,"--help",6)) || (len==1 && *p=='?'))
            return StrNew("CalUsage;");

        if (len==2 && *p=='-') {
            switch (p[1]) {
                case 'm': monday=TRUE; break;
                case 's': monday=FALSE; break;
                case '3': span=3; break;
                case 'y': span=12; break;
                case 'h': return StrNew("CalUsage;");
                default: return StrNew("CalUsage(TRUE);");
            }
        } else {
            if (count==2)
                return StrNew("CalUsage(TRUE);");
            value=0;
            for (digit=p;digit<end;digit++) {
                if (*digit<'0' || *digit>'9')
                    return StrNew("CalUsage(TRUE);");
                value=value*10+*digit-'0';
                if (value>9999)
                    return StrNew("CalUsage(TRUE);");
            }
            if (!value)
                return StrNew("CalUsage(TRUE);");
            args[count++]=value;
        }
        p=end;
    }

    if (count==1) {
        year=args[0];
        if (span==1)
            span=12;
    } else if (count==2) {
        month=args[0];
        year=args[1];
    }
    return MStrPrint("Cal(%d,%d,%d,%d);",month,year,span,monday);
}

U8 *CalGetStr2(I64 flags)
{
    U8 *line,*expanded;

    line=(*cal_prev_getstr2)(flags);
    if (line && cal_installed && Bt(&Fs->task_flags,TASKf_CMD_LINE_PMT)) {
        expanded=CalExpand(line);
        if (expanded) {
            Free(line);
            return expanded;
        }
    }
    return line;
}

public U0 CalOn()
{
    if (Fs!=adam_task) {
        "Load with AdamFile(). To re-enable, run Adam(\"CalOn;\");\n";
        return;
    }
    if (cal_installed)
        return;
    if (!fp_getstr2) {
        "Cal needs an active input handler.\n";
        return;
    }

    cal_prev_getstr2=fp_getstr2;
    cal_installed=TRUE;
    fp_getstr2=&CalGetStr2;
    "Calendar command enabled.\n";
}

public U0 CalOff()
{
    if (!cal_installed)
        return;
    if (fp_getstr2!=&CalGetStr2) {
        "Disable the newer input hook before Cal.\n";
        return;
    }

    fp_getstr2=cal_prev_getstr2;
    cal_installed=FALSE;
    "Calendar command disabled.\n";
}

CalOn;
