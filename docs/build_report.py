from reportlab.pdfgen import canvas
from reportlab.lib.pagesizes import A4
from reportlab.lib import colors
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import ImageReader
from pathlib import Path
from PIL import Image
import os, math, csv, json, re
from pypdf import PdfReader
base=Path.cwd()
root=base/'docs'/'screens'
dest=base/'build'/'MPDS-Report.pdf'
dest.parent.mkdir(exist_ok=True)
for name,file in [('Body','segoeui'),('Bold','segoeuib'),('Serif','georgia'),('Italic','georgiai'),('Mono','consola')]:
    pdfmetrics.registerFont(TTFont(name,str(Path(os.environ['WINDIR'])/'Fonts'/(file+'.ttf'))))
W,H=A4
L=42
R=W-L
A=W-2*L
ink='#152F29'; deep='#103E34'; green='#206752'; muted='#50675F'; line='#D7E3DB'; pale='#EDF4EE'
cream='#FAF6EC'; lime='#D4EDA7'; orange='#A05421'; white='#FFFFFF'
pdf=canvas.Canvas(str(dest),pagesize=A4,pageCompression=1)
pdf.setTitle('MPDS Project | Personal Finance and Budget Tracker')
pdf.setAuthor('OpenAI Codex | AI-generated demonstration')
pdf.setSubject('C++17 local application design, debugging and verification')
page=0
def c(s):return colors.HexColor(s)
def width(s,font='Body',size=11):return pdfmetrics.stringWidth(s,font,size)
def text(x,y,s,size=11,font='Body',color=ink,align='left',limit=None):
    if limit and width(s,font,size)>limit+.2:print('WIDE',page,s[:40],round(width(s,font,size)-limit))
    pdf.setFillColor(c(color));pdf.setFont(font,size)
    getattr(pdf,{'left':'drawString','right':'drawRightString','center':'drawCentredString'}[align])(x,H-y,s)
def box(x,y,w,h,fill=pale,r=7,stroke=None):
    pdf.setFillColor(c(fill));pdf.setStrokeColor(c(stroke or fill));pdf.setLineWidth(.65)
    pdf.roundRect(x,H-y-h,w,h,r,fill=1,stroke=int(bool(stroke)))
def rule(x,y,x2,y2,col=line,th=.8):
    pdf.setStrokeColor(c(col));pdf.setLineWidth(th);pdf.line(x,H-y,x2,H-y2)
def wrap(s,w,font='Body',size=11):
    result=[]
    for part in s.split('\n'):
        row=''
        for word in part.split():
            if row and width(row+' '+word,font,size)>w:
                result.append(row);row=''
            row=(row+' '+word).strip()
        result.append(row)
    return result
def para(y,s,x=L,w=A,size=11.2,lead=16.8,font='Body',color=ink):
    rows=wrap(s,w,font,size)
    for row in rows:
        text(x,y,row,size,font,color,limit=w);y+=lead
    return y
def label(y,s,x=L):
    text(x,y,s,9,'Bold',green)
def head(y,s):
    text(L,y,s,15,'Bold',ink,limit=A)
def begin(section,title,subtitle=None):
    global page
    if page:pdf.showPage()
    page+=1
    pdf.bookmarkPage('p'+str(page));pdf.addOutlineEntry(title,'p'+str(page))
    text(L,37,'MPDS    /    '+section.upper(),9,'Bold',green)
    text(R,37,'DI21011     4.11',9,'Bold',muted,'right')
    rule(L,49,R,49)
    text(L,91,title,25,'Serif',ink,limit=A)
    if subtitle:para(116,subtitle,size=11,lead=15.8,color=muted)
    rule(L,790,R,790)
    text(L,810,'AI-generated engineering demonstration     /     C++17     /     Windows',8.4,'Body',muted)
    text(R,810,f'MPDS   1.0       /       {page:02d}',8.7,'Bold',green,'right')
def note(y,tag,s,h=78):
    box(L,y,A,h,pale);text(L+15,y+20,tag,10,'Bold',green)
    end=para(y+39,s,L+15,A-30,10.3,14.5)
    if end>y+h+5: print('NOTE',page,tag,end-y-h)
def table(y,cols,rows,fs=10,lead=13.5,pad=8):
    assert abs(sum(cols)-A)<1
    for n,row in enumerate(rows):
        font='Bold' if not n else 'Body'
        lines=[wrap(s,w-pad*2,font,fs) for s,w in zip(row,cols)]
        h=max(map(len,lines))*lead+pad*2
        if not n or n%2==1:box(L,y,A,h,deep if not n else pale,0)
        x=L
        for j,(w,cell) in enumerate(zip(cols,lines)):
            for i,val in enumerate(cell):
                f='Bold' if (j==0 or not n) else 'Body'
                text(x+pad,y+pad+fs+i*lead,val,fs,f,white if not n else (green if j==0 else ink),limit=w-2*pad+1)
            x+=w
        y+=h
    rule(L,y,R,y)
    print('table ends',page,round(y))
    return y
def image(name,x,y,w,h=None):
    path=root/(name+'.png');im=Image.open(path)
    factor=min(w/im.width, h/im.height if h else 999)
    dw=im.width*factor;dh=im.height*factor
    x+=(w-dw)/2
    pdf.drawImage(str(path),x,H-y-dh,dw,dh,mask='auto')
    pdf.setStrokeColor(c(line));pdf.setLineWidth(.6);pdf.rect(x,H-y-dh,dw,dh)
    return dh
def code(y,s,sz=9.2,lead=13.5):
    lines=s.strip('\n').split('\n')
    box(L,y,A,len(lines)*lead+23,deep)
    for i,row in enumerate(lines):text(L+13,y+19+i*lead,row,sz,'Mono',lime if i==0 else white,limit=A-26)
    return y+len(lines)*lead+23
def node(x,y,w,h,title,sub='',kind='normal'):
    dark=kind=='dark'
    box(x,y,w,h,deep if dark else cream if kind=='alt' else pale,9)
    text(x+w/2,y+h/2+(0 if sub else 4)- (3 if sub else 0),title,10.4,'Bold',white if dark else ink,'center',w-8)
    if sub:text(x+w/2,y+h/2+12,sub,9,'Body',lime if dark else muted,'center',w-10)
def arrow(x1,y1,x2,y2):
    angle=math.atan2(y2-y1,x2-x1)
    rule(x1,y1,x2,y2,green,1)
    for a in [-.48,.48]:
        rule(x2,y2,x2-6*math.cos(angle+a),y2-6*math.sin(angle+a),green,1)
def field(name,x,y,w,h=24,multi=False):
    pdf.acroForm.textfield(name=name,tooltip=name.replace('_',' '),x=x,y=H-y-h,width=w,height=h,
        borderWidth=.55,borderColor=c('#B7CCC2'),fillColor=c('#F7FAF6'),textColor=c(ink),fontName='Helvetica',
        fontSize=9,maxlen=(450 if multi else 64),fieldFlags='multiline' if multi else '',forceBorder=True)
def link(y,title,href):
    text(L,y,title,11,'Bold',green,limit=A)
    pdf.linkURL(href,(L,H-y-3,L+width(title,'Bold',11),H-y+12),relative=0,thickness=0)
    text(L,y+16,href,8.3,'Body',muted,limit=A)
    pdf.linkURL(href,(L,H-y-20,L+width(href,'Body',8.3),H-y-5),relative=0,thickness=0)

begin('Disclosure','Use of AI declaration')
box(L,118,A,105,deep,11)
text(L+19,148,'INDEPENDENT DEMONSTRATION',10,'Bold',lime)
para(174,'OpenAI Codex generated this implementation, report and demonstration. No student contribution or assessment claim is made.',L+19,A-38,14,20,'Serif',white)
head(262,'Purpose and authorship')
para(287,'This exercise uses the personal finance brief to evaluate an AI system’s ability to implement and test a complete local application. The public revisions show how the program and its interface evolved. The report follows a team format to illustrate the expected documentation.')
head(374,'What the AI produced')
table(390,[126,A-126],[
 ['Work area','Scope of assistance'],
 ['Engineering','Designed and wrote the C++17 application, browser client, launch scripts, synthetic ledger, build file and test programs.'],
 ['Verification','Ran builds and scripted checks, investigated failures, captured live interface screenshots and compared the outputs.'],
 ['Documentation','Wrote the analysis, drew the architecture and process diagrams, selected source excerpts and prepared the self-evaluation.'],
 ['Media','Scripted the in-app demonstration, recorded the browser and prepared bilingual captions. Windows speech synthesis voices the English narration.']
],10.2,14,8)
head(666,'Scope of the declaration')
para(689,'The example specification restricts AI use for assessed work [1, §7]. This AI-authored package is a reference demonstration outside that assessment. The contribution form is intentionally blank. Its three spaces identify no real participants.',size=10.8)
text(L,766,'Tool attribution     OpenAI Codex, 12 December 2026. See references [1] and [6].',9,'Body',muted)

begin('Team project report','Personal finance and budget tracking')
text(L,120,'MPDS Project',17,'Bold',green)
para(146,'How much can a person spend in a category this month, and which records explain the remaining balance?',size=12,lead=17,color=muted)
image('auth',L,187,A)
label(560,'MODULE')
label(560,'REPORT DATE',232)
label(560,'RELEASE',439)
text(L,582,'DI21011  /  C++',13,'Bold')
text(232,582,'12 December 2026',13,'Bold')
text(439,582,'v1.0.0',13,'Bold')
rule(L,605,R,605)
label(635,'TEAM MEMBERS')
for i in range(3):
    x=L+i*(A+12)/3
    text(x,658,f'Member {i+1}',9,'Body',muted)
    field(f'cover_member_{i+1}',x,667,(A-24)/3)
label(721,'SUBMISSION DATE')
field('submission_date',L,732,159)
text(L+177,749,'Unsubmitted example. See the blank team form on page 16.',9.6,'Body',muted)

begin('01   /   Problem and scope','A budget that can be checked','A useful warning must lead back to the entries that caused it. Every amount below can be reproduced in the supplied sample ledger.')
box(L,156,A,101,deep)
for i,(a,b) in enumerate([('Monthly food limit','¥900.00'),('Already spent','¥738.00'),('Available for dinner','¥162.00')]):
    x=L+16+i*166
    text(x,188,a,10,'Body',lime);text(x,225,b,23,'Serif',white)
head(294,'Acceptance criteria')
table(311,[106,282,A-388],[
 ['Capability','Observable behaviour','Evidence'],
 ['Identity','Register and sign in. Only the signed-in owner can access or change a record.','T16–T21, T27–T29'],
 ['Transactions','Create, edit, delete and restore positive, dated income or expense records.','T1–T13, W8–W13'],
 ['Budget','Set a category limit by month. Warn at 80% and 100% without blocking genuine spending.','T22–T25, W9–W11'],
 ['Query and CSV','Combine an inclusive range, category, type and keyword. Order by date or amount and export.','T30–T35, W3–W6'],
 ['Monthly report','Calculate income, expenses, net and savings. Show category bars and the five largest expenses.','T26, T31, T41–T43'],
 ['Recurrence','Post the current month once per rule on login. Clamp invalid month-end days.','T36–T40, W20–W22'],
 ['Persistence','Reject invalid files and handle blocked writes without changing previously saved values.','T44–T49, T64']
],9.8,13.8,7.3)
note(692,'Scope and platform','One local Windows computer, one writer and CNY amounts. The app does not connect to a bank or move money. The browser and console share the same rules.',72)

begin('02   /   Overall design','One ledger, two interfaces','The command-line menu and the local browser are alternate routes into the same domain layer. Only that layer can commit changes to the store.')
node(L,164,234,53,'Console menu','console.cpp   /   standard streams')
node(R-234,164,234,53,'Browser client','HTML, CSS and JavaScript')
node(R-234,245,234,52,'Loopback adapter','web.cpp  →  api.cpp')
arrow(R-117,217,R-117,245)
arrow(L+117,217,L+117,330)
arrow(R-117,297,R-117,330)
node(L,330,A,60,'Ledger   /   ledger.cpp','Authentication, ownership, queries, posting, budgets and aggregation','dark')
arrow(L+117,390,L+117,422);arrow(R-117,390,R-117,422)
node(L,422,234,52,'Validation and formatting','model.cpp  /  Windows CNG','alt')
node(R-234,422,234,52,'File store','store.cpp  /  exclusive file handle','alt')
arrow(R-117,474,R-117,502)
node(R-234,502,234,50,'Four local tables','users, transactions, budgets, recurring')
text(L,523,'Figure 1    Runtime responsibilities',10,'Bold',green)
para(541,'Arrows indicate requests or calls.',L,220,9.5,14,color=muted)
head(594,'Why the interfaces agree')
para(617,'Both paths call Ledger::put, query and report. The API serialises cents as integers. The client formats them as currency. A preview estimates budget headroom, but the C++ ledger recomputes the result when a change is saved.')
head(695,'Process boundary')
para(718,'The UI server listens on 127.0.0.1 at a system-assigned port. It serves a short list of static files. A browser session expires after 30 idle minutes. A second app instance cannot open the same data directory while the first holds its lock.',size=10.8,lead=15.5)

begin('03   /   Detailed design','Records and file integrity','The four CSV tables form a small relational model. Each file has a fixed header. Record ownership is checked against the accounts table at startup.')
table(154,[113,198,A-311],[
 ['File','Identity and contents','Rules'],
 ['users.csv','Username, hexadecimal salt, password verifier.','Unique username. Each account has a fresh random salt.'],
 ['transactions.csv','ID, owner, date, type, category, amount, note, occurrence, deleted flag.','Positive amount in decimal text. A hidden row remains available for recovery.'],
 ['budgets.csv','Owner, month, category and spending limit.','Composite key is unique. Copy skips existing keys.'],
 ['recurring.csv','Rule ID, owner, day, type, category, amount, note and active flag.','Day is 1–31. A paused rule does not generate a new entry.']
],9.9,14.1,8)
head(421,'Representing money and dates')
para(446,'Money is a signed 64-bit count of cents. The parser accepts 0.01 through 99,999,999.99 with at most two fractional digits. It rejects exponents and excess precision. Gregorian dates use padded YYYY-MM-DD from 1900 to 9999, so string order matches calendar order.')
head(536,'Saving a single change')
para(561,'Each mutation prepares a candidate vector. The store encodes it to a temporary file in the same directory, checks the closed stream and requests replacement with MoveFileExW [3]. Only then does the ledger swap the candidate into memory. Tests T44–T46 deliberately block the temporary file.')
head(652,'CSV conventions')
para(677,'A quoted field doubles embedded quotation marks [4]. Embedded newlines are rejected. External exports use a UTF-8 byte-order mark and CRLF endings. Notes and categories starting with an obvious spreadsheet formula prefix receive an apostrophe on export. Internal values are unchanged.')
text(L,766,'Limits     100,000 rows per table. The CSV contents are readable by a local file owner.',9.5,'Bold',green)

begin('04   /   Module flow','Signing in and posting once','The occurrence key is independent of the transaction date. An edited or deleted posting still reserves its rule and original month.')
x=L;w=258;cx=x+w/2;right=347;rw=R-right
for j,(title,sub) in enumerate([('Verify account','username, password, local date'),('Credentials match?','salted password verifier'),('Collect occurrence keys','include previously deleted rows'),('Missing active rule this month?','rule ID + YYYY-MM'),('Stage a dated entry for each gap','min(rule day, days in month)'),('Save batch if needed','return posting count and alerts')]):
    y=154+j*69
    node(x,y,w,45,title,sub,'dark' if j in [0,5] else 'normal')
    if j<5:arrow(cx,y+45,cx,y+69)
node(right,223,rw,45,'Deny access','Leave session signed out','alt')
arrow(x+w,245,right,245);text(313,238,'No',9,'Bold',orange)
text(cx+7,282,'Yes',9,'Bold',green)
node(right,361,rw,45,'No new entry','Existing rows remain intact','alt')
arrow(x+w,383,right,383);text(313,376,'No',9,'Bold',orange)
text(cx+7,420,'Yes',9,'Bold',green)
rule(right+rw/2,406,right+rw/2,521,green)
arrow(right+rw/2,521,x+w,521)
text(L,564,'Figure 2    Ledger::login → post → notice',9.5,'Bold',green)
head(602,'Password handling')
para(624,'Registration uses 16 random bytes from Windows CNG. Their hexadecimal representation becomes the salt input to PBKDF2-HMAC-SHA256 with 600,000 iterations and a 32-byte output [2]. Login derives the same value and compares all bytes of the two fixed-size verifiers.',size=10.7,lead=15.5)
note(699,'What “current month” means','Login posts all enabled rules for this calendar month, including later dates. A February rule for day 31 becomes day 29 in 2024. No missed month is backfilled.',73)

begin('05   /   Module contracts','From a purchase to a warning','The UI and console pass typed inputs to the ledger. The ledger controls ownership, validation, calculation and storage.')
table(152,[121,189,A-310],[
 ['Call','Inputs','Output or effect'],
 ['Ledger::put','ID or zero, date, type, category, cents, note.','Saved entry ID and applicable warning messages.'],
 ['Ledger::budget','Month, category and limit.','Insert or replace one owner-specific budget.'],
 ['Ledger::query','Date bounds, category, type, sort key and keyword.','Vector of visible entries in deterministic order.'],
 ['Ledger::report','Calendar month.','Totals, expense groups, limits and up to five entries.'],
 ['exportCsv','Filtered and ordered entries.','CSV bytes with the same ordering, across all pages.']
],9.9,13.9,7)
head(409,'Decision path for a saved expense')
nodes=[(L,432,146,'Validate input','owner and record'),(L+181,432,146,'Write candidate','replace CSV on success'),(L+362,432,A-362,'Calculate spend','same month and category')]
for x,y,w,t,s in nodes:node(x,y,w,51,t,s)
arrow(L+146,457,L+181,457);arrow(L+327,457,L+362,457)
rule(L+436,483,L+436,503,green);rule(L+73,503,L+436,503,green)
for j,(title,sub) in enumerate([('Under 80%','or no budget'),('80% to below 100%','watch'),('100% or above','limit reached')]):
    xx=L+j*181;arrow(xx+73,503,xx+73,527)
    node(xx,527,146,50,title,sub,['normal','alt','dark'][j])
text(L,598,'Figure 3    A failed write returns an error before any totals change.',9.5,'Bold',green)
head(634,'Calculation and display')
para(657,'Net = income − expenses. Savings rate = 100 × net / income, shown to one decimal place. When income is zero the rate is N/A. A negative net gives a negative rate when income is positive.')
para(721,'The text chart scales spending against the largest category using at most 24 marks. The ring divides each category by total expenses. Each budget bar uses its own monthly cap. These three denominators answer different questions.',size=10.7,lead=15)

begin('06   /   Implementation','Code that determines the result','These extracts come directly from the application sources. The complete listing is supplied in the source archive under src/ and include/.')
def take(file,start,stop):
    s=Path(file).read_text(encoding='utf8')
    a=s.index(start);b=s.index(stop,a)+len(stop)
    return s[a:b]
label(161,'LISTING 1     SRC/MODEL.CPP')
code(173,take('src/model.cpp','string level(const Group& g)', '\n}'),10,14.8)
para(309,'Integer comparison avoids rounding a ratio just below a threshold. At 7,999 cents against a 10,000-cent cap, 39,995 is still less than 40,000. At 8,000 cents the comparison becomes true. The upper threshold is checked first.',size=10.8,lead=15.5)
label(396,'LISTING 2     INCLUDE/LEDGER.HPP')
code(408,take('include/ledger.hpp','template<class T>', '    }'),9.7,14)
para(530,'If the write throws, control leaves commit before swap. The previous in-memory vector therefore remains available for a retry.',size=10.8,lead=15.5)
label(587,'LISTING 3     SRC/LEDGER.CPP')
code(600,take('src/ledger.cpp','size_t count = std::min<size_t>', '    result.top.resize(count);'),8.6,13)
para(728,'Partial sorting selects up to five expenses [5]. For equal amounts the greater ID appears first. With E expenses this selection costs O(E log 5) and uses the monthly expense vector.',size=10.6,lead=15.2)

begin('07   /   Execution','The December benchmark','Sign in with the public sample account demo / demo2026. The sample opens December 2026, independently of the month used for new automatic postings.')
image('overview',L,157,A)
text(L,586,'Figure 4    Live browser interface, before any edits. All amounts are in CNY.',9.5,'Bold',green)
head(623,'Reconcile the opening balance')
para(647,'Salary of 7,800.00 and freelance income of 960.00 total 8,760.00. The ten expense rows total 3,961.50. Subtraction leaves 4,798.50. Dividing that balance by income gives 54.8% after rounding.')
para(714,'Housing accounts for 55.5% of expenses. Its 88% budget bar uses a different base, the housing limit of 2,500.00. Selecting Food in the ring opens the three underlying transactions.',size=10.8,lead=15.5)

begin('08   /   Execution','Checking the dinner receipt','The recorded demonstration tests one purchase through preview, save, edit, deletion, recovery and a second login.')
image('focus-form',L,151,242,267)
label(172,'BEFORE SAVING',L+257)
para(197,'The Food limit is 900.00. Existing spending is 738.00, so the original headroom is 162.00.',L+257,A-257,10.6,15.5)
para(262,'Entering 200.00 previews a 38.00 overrun. Changing the input to 162.00 brings the projected remainder to zero.',L+257,A-257,10.6,15.5)
para(342,'A preview does not write a row. The application saves the expense only when the user chooses Save.',L+257,A-257,10.6,15.5)
text(L,435,'Figure 5    The preview shows zero remaining before the 162.00 purchase is saved.',9.4,'Bold',green)
image('focus-limit',L,457,A,202)
text(L,681,'Figure 6    The saved purchase reaches the 900.00 Food limit. The warning stays visible.',9.4,'Bold',green)
para(708,'The receipt is corrected to 150.00. Food becomes 888.00, leaving 12.00. Overall spending is now 4,111.50 and net is 4,648.50. Deletion temporarily restores the opening net. Recovery and a second login both produce 4,648.50.',size=10.8,lead=15.5)

begin('09   /   Debugging','What changed during testing','Five releases preserve the transition from a text-only ledger to a tested graphical demonstration. The first four releases contain the application changes.')
table(151,[82,98,A-180],[
 ['Release','Revision','Decision and evidence'],
 ['v0.1.0','25f22b2','Establish the console baseline and 52 reproducible checks.'],
 ['v0.2.0','14a5663','Run the five browser views against the C++ ledger. Exercise edits, exports and narrow layouts.'],
 ['v0.3.0','e0ede08','Add half-year comparison, keyword search, pre-save warnings, recovery and budget copying.'],
 ['v0.4.0','954e2a2','Add Chinese interface text and cross-interface verification. The automated suite reaches 115 checks.'],
 ['v1.0.0','Release tag','Package the application, verification evidence, report and recorded walkthrough.']
],10,14,7)
head(419,'A build failed before the program started')
para(444,'The MinGW assembler could not open a temporary object path containing a Chinese username. Pointing the temporary directory at the project still produced an absolute path. The Makefile now compiles each translation unit with -pipe and a named relative object file. A fresh clone built with warnings treated as errors.')
head(548,'An edit left the old threshold on screen')
para(573,'W11 failed after changing a 162.00 expense to 1.25. The browser exposed the hidden input named id through form.id, so the handler skipped the editor branch. Reading the attribute explicitly restored the save. The repeated test showed the 80% warning, then confirmed cancellation and deletion in W12 and W13.')
head(676,'A correct chart obscured a useful comparison')
para(701,'A single rent payment dominated daily spending. The new default shows six monthly income and expense pairs. The daily option remains available. W30 and W31 verify both series lengths. Whether this improves interpretation for new users still requires a usability study.',size=10.7,lead=15.5)

begin('10   /   Testing','Expected and observed results','Selected rows from tests/results.csv. The suite starts with a fresh copy of the synthetic data. The CSV contains all 64 results, including invalid-input cases.')
with open('tests/results.csv',encoding='utf-8-sig',newline='') as f:
    cases=list(csv.reader(f))
chosen=[1,3,5,10,11,15,19,21,23,24,25,26,28,31,33,36,37,38,41,44,46,49,51,57,61,64]
sel=[cases[0]]+[cases[i] for i in chosen]
for v in sel:
    v[2]=v[2].replace('>=','≥');v[3]=v[3].replace('>=','≥')
end=table(154,[35,164,132,132,A-463],sel,8.7,11.3,4.35)
para(end+25,'T24 and T25 use a separate 100.00 test cap. T36 uses February 2024. T44 creates a directory at the temporary output path to force a save failure. T45 checks the original file byte for byte.',size=10,lead=14.2,color=muted)

begin('11   /   Verification','Independent paths to the same total','Browser checks exercise the running executable. Cross-interface checks then close the server and start the console in the same temporary working directory.')
for j,(num,msg) in enumerate([('64','C++ checks'),('42','Browser checks'),('09','Cross-interface checks')]):
    x=L+j*174
    box(x,151,163,85,deep if j==0 else pale)
    text(x+14,193,num,28,'Serif',white if j==0 else deep)
    text(x+14,218,msg,10,'Bold',lime if j==0 else green)
head(269,'Browser and persistence evidence')
table(285,[65,172,147,A-384],[
 ['ID','Action','Expected','Observed'],
 ['W3–6','Filter Food, sort by amount and download.','Three rows with Campus cafe first.','3 rows, expected order.'],
 ['W10–11','Reach the cap and lower the purchase.','Limit then watch.','100% then 80% alert.'],
 ['W20–21','Sign in twice after creating an expense rule.','Net stays at −10.00.','−10.00 on both logins.'],
 ['W23–29','Render five views at seven widths, 320–1440 px.','No document overflow.','35 layouts fit.'],
 ['W38–42','Switch languages, try zero and retain a query.','Localised validation, unchanged totals.','Chinese alert and identical net.'],
 ['X4–7','Open a saved browser ledger in the console.','−99,999,999.99 and one filtered UTF-8 row.','Matching total, text and row count.'],
 ['X8–9','Save in console, send invalid input then EOF.','Persist data, exit normally.','CSV updated, exit code 0.']
],9.6,13.4,7.2)
head(660,'What the count means')
para(684,'The 115 named assertions include the layout groups above. They ran on Windows with g++ 16.1.0 and headless Microsoft Edge. They do not establish compatibility with other operating systems, resistance to hostile users, or a user satisfaction score.',size=10.6,lead=15.2)
text(L,766,'Evidence     tests/ui-results.txt     ·     tests/cross-results.txt     ·     tests/results.csv',9.5,'Bold',green)

begin('12   /   Evaluation','Summary and self-assessment','Engineering estimate against the 100-point rubric [1, §8]. No instructor grade, student self-rating or peer rating is implied.')
table(150,[120,68,A-188],[
 ['Criterion','Estimate','Reason for the estimate'],
 ['Running result','27 / 30','Clean build and repeatable results on Windows. No second operating system or extended endurance run.'],
 ['Functionality','15 / 15','All eight topic requirements have observable behaviour and reproducible evidence.'],
 ['Structure','13 / 15','UI, domain and storage are separate. The HTTP adapter is intentionally narrow and file updates copy full tables.'],
 ['Innovation','8 / 10','Editable previews, non-overwriting budget copy, drill-down, restore and bilingual UI. No user study.'],
 ['Report','25 / 30','Traceable tests, diagrams and debugging evidence. Human team evidence is absent by design.'],
 ['Total','88 / 100','Provisional technical self-assessment for this demonstration.']
],10.1,14.3,7.4)
head(483,'Performance and trade-offs')
para(507,'A query scans N rows and sorts K matches in O(N + K log K). Report grouping uses a map and costs O(N log C) for C categories. Each save rewrites one table. That makes rollback easy to reason about but grows expensive for a large ledger.')
head(592,'What to change next')
para(616,'For larger data, benchmark the rewrite cost before moving to an indexed transactional store. For a shared computer, separate operating-system profiles or encrypted storage would be necessary. An application password alone cannot prevent direct CSV access.')
note(693,'Conclusion','The 150.00 receipt reduces the original 4,798.50 balance to 4,648.50. The report reproduces that figure after recovery and sign-in. The same ledger remains readable through the console.',78)

begin('13   /   Reproduction','Build notes and references','The executable targets Windows 10/11 with the MSYS2 UCRT64 toolchain. Run these commands from the extracted source root with g++ and mingw32-make on PATH.')
code(152,'mingw32-make -j4\nmingw32-make test\n.\\mpds.exe                 # console\n.\\mpds.exe --ui            # graphical interface',10.3,15)
para(262,'Close one interface before opening the other. To replay browser checks, make Playwright available to Node.js and install Edge. Run node tests/ui.cjs and node tests/cross.cjs. These tools are used for verification only.',size=10.6,lead=15.3)
head(335,'Sources and tools')
text(L,363,'[1]  DI21011 — C/C++ Team Project Specification, 2026–2027, semester 1.',10.7,'Bold',green)
text(L,381,'User-supplied brief, §§2, 4.11, 5–9 and Appendices A–B. The original document is excluded.',9.6,'Body',muted)
link(420,'[2]  Microsoft Learn. BCryptDeriveKeyPBKDF2 function.','https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcryptderivekeypbkdf2')
link(472,'[3]  Microsoft Learn. MoveFileExW function.','https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexw')
link(524,'[4]  Y. Shafranovich. RFC 4180, section 2. October 2005.','https://www.rfc-editor.org/rfc/rfc4180')
link(576,'[5]  cppreference. std::partial_sort.','https://en.cppreference.com/w/cpp/algorithm/partial_sort.html')
link(628,'[6]  OpenAI. Codex. AI assistance described on page 1.','https://openai.com/codex/')
link(680,'[7]  MPDS Project. Versioned source and verification records.','https://github.com/dingking928151/MPDS-Project')
para(738,'Web references checked on 12 December 2026. All displayed financial records are synthetic. The program uses Windows system libraries and the C++ standard library.',size=9.8,lead=14,color=muted)

begin('Appendix A','Team project contribution report','MPDS Project    /    Personal Finance and Budget Tracker. The fields below are intentionally blank. No three-person team participated in this demonstration.')
label(154,'TEAM LEADER');label(154,'DATE',344)
field('team_leader',L,164,284);field('team_date',344,164,R-344)
for j in range(3):
    y=206+j*154
    rule(L,y,R,y)
    text(L,y+18,f'Member {j+1}',11,'Bold',green)
    field(f'member_{j+1}_name',L+65,y+3,207,21)
    text(L+284,y+18,'Self / 10',9,'Body',muted);field(f'member_{j+1}_self_rating',L+330,y+3,46,21)
    text(L+390,y+18,'Team / 10',9,'Body',muted);field(f'member_{j+1}_team_rating',L+446,y+3,A-446,21)
    for offset,key,title in [(0,'work','Contributions'),(1,'challenge','Challenges and solutions'),(2,'collaboration','Collaboration'),(3,'reason','Rating rationale')]:
        xx=L+(offset%2)*261;yy=y+40+(offset//2)*54
        text(xx,yy,title,8.8,'Bold',muted)
        field(f'member_{j+1}_{key}',xx,yy+5,250,31,True)
rule(L,668,R,668)
text(L,688,'Overall collaboration, allocation of work and decisions',10,'Bold',green)
field('overall_collaboration',L,699,A,65,True)
pdf.save()
reader=PdfReader(str(dest))
print('PDF pages',len(reader.pages),'fields',len(reader.get_fields()),'bytes',dest.stat().st_size)
assert len(reader.pages)==16 and len(reader.get_fields())==28
assert all(not (v.get('/V') or '') for v in reader.get_fields().values())
assert all(len(p.extract_text())>180 for p in reader.pages)
assert 'Use of AI declaration' in reader.pages[0].extract_text()
