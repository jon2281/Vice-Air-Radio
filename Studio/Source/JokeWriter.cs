using System;
using System.Net;
using System.IO;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

// Put the premise in the producer's hands. Let the model do just the turn.
internal static class JokeWriter {
    static readonly Dictionary<string,string[]> starts = new Dictionary<string,string[]> {
        {"rewind",new[]{
            "You've just put us back at the start of the chorus.|The backing singers have demanded overtime.",
            "That parking ticket's back on my windscreen.|Good. This time I'll move the car.",
            "Hang on, that was my good side.|Can we go back and get a photo?",
            "You've just uncancelled my date.|Quick, give me the phone.",
            "Hang on, I've just sneezed twice. Same sneeze.|Do I bless myself or invoice you?",
            "We're back at that red light again.|We're practically engaged to the driver next door.",
            "That rewind's put the biscuit back in my tea.|Get a spoon under it this time.",
            "My mum's calling again.|You could've rewound a bit further into her holiday.",
            "There goes that missed turning again.|I can hear the satnav taking a breath.",
            "You put my coffee back in the cup.|Now do the white trousers.",
            "We just went backwards through my horoscope.|It's much more accurate that way.",
            "We just went backwards through the toll booth.|They've still kept the change." }},
        {"general",new[]{
            "My mum's won a backstage tour of Vice Air.|She's brought a hoover.",
            "My date promised me a sea view.|We split a tin of tuna.",
            "A caller's just proposed to me on air.|I'll put him on hold till the wedding.",
            "The hotel promised me a room with character.|There's a man in it dressed as a pirate.",
            "A seagull's just stolen my chips.|At these prices he can pay half.",
            "A man wants a song for both his girlfriends.|They're sharing a taxi to his house.",
            "I tried a silent retreat last weekend.|They paid me to go home.",
            "My landlord's installed a rooftop pool.|My ceiling's come through.",
            "A caller wants the name of our last track.|He needs it for the noise complaint.",
            "My flat comes with a reserved parking space.|It's reserved for the landlord.",
            "The newsreader's wearing my sunglasses indoors.|I've seen his script. It's quite bright outside.",
            "The marina's offering a free boat ride.|It's a tow back to the car park." }},
        {"news",new[]{
            "Our newsreader's working from home today.|His daughter just corrected the sports results.",
            "We're still waiting for a statement from the mayor.|We've got his bank statement instead.",
            "That report was live from the harbour.|The seagull's kept the microphone.",
            "A correction to our story about a shark sighting.|The lifeguard was doing the backstroke.",
            "We promised to bring you both sides.|One of them is garlic bread.",
            "We sent a reporter to cover that traffic jam.|He's now the blue car on the map.",
            "Our anonymous source has asked us to disguise his voice.|We've given him a kazoo.",
            "A correction to our story about a missing yacht.|Our reporter was at the wrong marina.",
            "One small correction to our restaurant review.|Our reporter ate the display model.",
            "Our reporter never misses a word on the autocue.|He just said pause for applause.",
            "The studio cat has issued a statement.|I can't read it. He's sitting on it.",
            "Thanks to the traffic team for that update.|We'll let you out of the car park now." }},
        {"night",new[]{
            "The bouncer said my name wasn't on the list.|It was on the poster behind him.",
            "I love this city after dark.|I look ten years younger without streetlights.",
            "My neighbour thinks everyone should be in bed by now.|He's shouting it through a megaphone.",
            "They gave me a key for the night shift.|It opens the biscuit tin.",
            "The night shift comes with unlimited coffee.|I can hear the ink drying on my payslip.",
            "The moon looks enormous tonight.|Oh, it's a pizza sign.",
            "There's a queue outside my favourite club.|The bouncer's at the front trying to get paid.",
            "I'm on the late shift again.|At least the slippers are tax deductible.",
            "My date suggested watching the sunrise together.|He's still looking for a parking space.",
            "My neighbour says I sing in my sleep.|I'd love to know who does the harmonies.",
            "My date took me somewhere open all night.|I wasn't expecting to help fold his laundry.",
            "The all-night diner knows my order so well.|They start apologising as I walk in." }},
        {"engine",new[]{
            "That engine's making a funny noise.|It's handed in its notice.",
            "I can hear your exhaust from here.|I've just given it the breakfast slot.",
            "Did your engine just cough?|The woman at the crossing said bless you.",
            "That rattle sounds expensive.|Please tell me that's loose change.",
            "Your mechanic's just called.|You've paid for his second pool.",
            "The dashboard's all lit up.|I didn't get you anything for Christmas.",
            "I used to drive a car that made that noise.|I still get Christmas cards from the garage.",
            "You know that knocking sound under your bonnet?|It's keeping time better than our drummer.",
            "I recognise that engine note.|My washing machine does it with one trainer in.",
            "Your car just did a lovely drum roll.|I think a very expensive light's coming on.",
            "My mechanic played me a recording of that rattle.|He's selling it as a ringtone.",
            "Your dashboard's doing a light show.|Is there an interval or do we walk home?" }},
        {"stars",new[]{
            "Quite the police escort you've got there.|My wedding car came with one miserable ribbon.",
            "You've got flashing lights behind you.|The DJ only knows one tune.",
            "That's a lot of flashing lights in the mirror.|My producer's asked if we can hire them.",
            "The police seem very keen to meet you.|My date wouldn't even call me back.",
            "That's quite a queue behind you.|Tell them it's one autograph each.",
            "So many stars and nobody's asked for an autograph.|They want a signature on the ticket.",
            "You've brought a lot of uniforms with you.|The guest list just says plus one.",
            "The police are following you.|I preferred it when that meant social media.",
            "That's quite a convoy behind you.|You said you were bringing a friend.",
            "You're getting a lot of attention out there.|My publicist would like your number.",
            "The police have requested a song.|They'd like something you can pull over to.",
            "I asked for a caller at random.|The entire police force is on line one." }},
        {"weather",new[]{
            "I asked for the forecast.|He stuck his arm out the window.",
            "I can barely see the end of my bonnet.|I've just tried to unlock a skip.",
            "We've lost the view from the traffic camera.|The seagull's built a nest round the lens.",
            "I tried to read the number on that bus.|I've just missed my stop in two languages.",
            "Our weatherman says he can see for miles.|That's the photo on the studio wall, love.",
            "Visibility's poor across the city.|My ex looks gorgeous at this distance.",
            "I thought that was the sun coming through.|It's the sign above the chicken shop.",
            "Been waiting ages for those red lights to change.|It's the sign outside the chemist.",
            "Our weatherman says visibility is improving.|He's finally cleaned his glasses.",
            "I mistook the car wash for a tunnel.|On the bright side my bike's spotless.",
            "I tried to wave down a yellow cab.|That's one very confused school bus.",
            "My windscreen wipers have given up.|They're lying down together at the bottom." }},
        {"speed",new[]{
            "I've got a photo of you going past.|Would you like it in landscape or just streaks?",
            "That was quick.|My satnav's still halfway through the postcode.",
            "You're making very good time.|You win another minute at the lights.",
            "I asked for a quick lift.|I still haven't got my other leg in.",
            "You went past before I finished saying hello.|I'll catch the goodbye on the return trip.",
            "At that speed you'll be home before the pizza.|Give the delivery bloke my parking space.",
            "You nearly beat the chorus there.|The drummer's asked for a rematch.",
            "My taxi driver used to drive like that.|He charged me by the scream.",
            "I was going to say turn left.|That exit's a lovely memory now.",
            "You went by in a blur.|The speed camera's asking for a second take.",
            "The wind just blew my traffic notes away.|Could you drop them off at the next junction?",
            "You've done that lap so quickly.|The toll booth's still printing your first receipt." }},
        {"heart",new[]{
            "You saved this one.|My steering wheel knows the drum part by heart.",
            "I recognise that little heart.|The neighbours know the words by now.",
            "There it is again, one of your favourites.|I've booked the passenger seat for backing vocals.",
            "You've made room for this song on your phone.|Which family photo had to go?",
            "This one made your favourites.|My last boyfriend didn't even make my contacts.",
            "I see you've put a heart on this song.|My dad still rings the station with a pen ready.",
            "You gave this song a heart.|The last time I did that we shared a mortgage.",
            "This is one of your keepers.|I'm letting you have the high note.",
            "You put a heart on this one.|Shall I put you down for a plus one?",
            "This one made your favourites list.|The hairbrush is yours. I'll take the mirror.",
            "You've saved this for a reason.|I heard the harmony through the closed windows.",
            "That chorus is living in your head.|At least one of you should be paying rent." }},
        {"skip",new[]{
            "You've skipped it before I could finish the introduction.|I'm still on the first syllable.",
            "That's the shortest relationship I've ever seen.|The drummer hadn't even taken his coat off.",
            "You didn't hang about there.|The first verse wants its deposit back.",
            "I'd just learned the dance for that one.|Now I'm in a tutu for the traffic report.",
            "That song's gone already.|I'll tell the band you were on another call.",
            "Straight past the chorus.|The backing singers can get an earlier bus.",
            "My producer bet you'd get to the chorus.|Pay up, that's a fiver.",
            "I've never seen a song go so quickly.|Can I get a refund on the record sleeve?",
            "Was it something I said?|The skip button's still warm.",
            "You sent that song straight back.|Would you like to see the dessert menu?",
            "All right, you've changed the track.|I'll put my tambourine away.",
            "That record barely touched the turntable.|It's still got the price sticker on." }}
    };
    // Small concrete prompts for improvisation. Keep the punchline private until
    // the blind writing pass is over. Only these fixed cues go to Ollama.
    static readonly Dictionary<string,string[]> props = new Dictionary<string,string[]> {
        {"rewind", "overtime|move the car|photo|phone|invoice|driver next door|spoon|holiday|satnav|white trousers|accurate|change".Split('|')},
        {"general","hoover|tuna|wedding|pirate|prices|taxi|paid|ceiling|complaint|landlord|script|car park".Split('|')},
        {"news","sports results|bank|microphone|lifeguard|garlic bread|traffic map|kazoo|marina|display|applause|sitting|car park".Split('|')},
        {"night","poster|streetlights|megaphone|biscuit|payslip|pizza|paid|slippers|parking|harmonies|laundry|apologising".Split('|')},
        {"engine","notice|breakfast|bless|change|pool|Christmas|garage|drummer|trainer|expensive|ringtone|interval".Split('|')},
        {"stars","wedding|tune|producer|date|autograph|ticket|guest list|social media|friend|publicist|pull over|line one".Split('|')},
        {"weather","window|unlock|nest|stop|photo|distance|chicken shop|chemist|glasses|bike|school bus|lying down".Split('|')},
        {"speed","landscape|postcode|minute|other leg|goodbye|delivery|drummer|scream|exit|camera|junction|receipt".Split('|')},
        {"heart","steering wheel|neighbours|passenger|photo|contacts|station|mortgage|high note|plus one|hairbrush|windows|rent".Split('|')},
        {"skip","syllable|drummer|deposit|tutu|band|singers|fiver|record|button|menu|tambourine|sticker".Split('|')}
    };
    static string Direction(string topic,int index){
        switch(topic){
        case "skip":return new[]{"The listener skipped so quickly that I'm still halfway through saying the first word.","Even the drummer was barely settled.","That verse signed a lease. The listener moved on.","I had a whole dance routine ready.","Help the DJ let the band down gently.","What do the unneeded singers do now?","The bet is lost as the driver skips. Collect your winnings.","The track didn't last long enough to unpack.","The button is having a busier shift than I am.","A rejected track is a meal sent back.","I practised all week for a part the listener just skipped.","The song was still brand new when you returned it."}[index];
        case "rewind":return new[]{
            "The backing singers have done this bit already. Treat the encore as a dispute over their wages.",
            "I get a second chance to beat the traffic warden. There's a tiny kindness I could have done for myself.",
            "Time can go backwards. My awful photo is already on somebody's phone.",
            "The date I wriggled out of is back on. Grab the phone and stop me agreeing to it.",
            "It's the same sneeze twice. How would a very petty business charge for that? Don't just demand money.",
            "We keep pulling up beside the same stranger. We've been at this light long enough for a whole relationship.",
            "A biscuit's about to dissolve in the tea for a second time. It's a rescue mission with a teaspoon.",
            "My mum will ring each time you undo the call. She's supposed to be away relaxing.",
            "I keep missing the very same turning. The satnav's confidence in me is visibly crumbling.",
            "You fixed the spilled drink. The stain I am wearing is the bigger issue.",
            "I can now predict something which has already happened. I'm making a career out of this.",
            "The toll booth collects in both directions. Who gets the change?"}[index];
        case "night":return "The overnight shift turns regular errands into odd little rituals.";
        case "speed":return "Finish a mundane task the driver was too quick for.";
        case "stars":return "Treat a police pursuit like excessive fan attention.";
        case "heart":return "A favourite song is getting far too much affection.";
        case "weather":return "Someone has mistaken one object for another in poor visibility.";
        case "news":return "An ordinary studio mishap spoils our attempt to sound official.";
        case "engine":return "Treat a noise or a dashboard warning as a very expensive message.";
        default:return "Bring a glamorous story back to an embarrassingly ordinary detail.";
        }
    }
    internal static string Prompt(string topic,string[] cards){
        if(!Theme(topic)||cards==null||cards.Length!=4)throw new InvalidDataException();
        var brief="You are Nina, a quick-witted British woman hosting Vice Air in Vice City. A driver is listening. Radio cue: "+topic+". "
            +"Complete each of the four setups with just a fresh spoken punchline, four to twelve words. The driver hears only the setup and your ending. "
            +"Turn a small moment into a delightfully petty personal inconvenience. Include the prop or a closely related object. Make the listener see it. Don't explain. "
            +"Examples of pace, do not copy: 'My gym sent a photo of my progress.' -> 'It was a screenshot of my direct debit.' "
            +"'The neighbours love my new speakers.' -> 'They sent the police round for an encore.' "
            +"Vary the rhythm. Use contractions. No notes, directions, filler, character names or song facts. One answer per key. Capitalise and punctuate.\n";
        return brief+string.Join("\n",cards.Select((card,i)=>{
            int index=Array.IndexOf(starts[topic],card);
            if(index<0)throw new InvalidDataException();
            return "ABCD"[i]+". Lead: "+card.Split('|')[0]+" Prop: "+props[topic][index]+". "+Direction(topic,index);
        }));
    }
    internal static bool KnownLead(string text){
        string x=Key(text)+" ";
        return leads.Any(l=>x.StartsWith(l,StringComparison.Ordinal));
    }
    internal static bool SameDraft(string a,string b){
        if(Similar(a,b))return true;
        string x=Key(a)+" ",y=Key(b)+" ";
        if(x.Length==1||y.Length==1)return false;
        // Reject the same premise with a different ending, including scripts
        // saved before this version and hand-edited takes from the same batch.
        if(x[0]==y[0]&&leads.Any(l=>x.StartsWith(l,StringComparison.Ordinal)&&y.StartsWith(l,StringComparison.Ordinal)))return true;
        return x.Split(' ').Zip(y.Split(' '),(u,v)=>u.Length>0&&u==v).TakeWhile(ok=>ok).Count()>=6;
    }
    static readonly object gate=new object();
    static readonly Random random=new Random();
    static readonly Dictionary<string,Queue<string>> bags = new Dictionary<string,Queue<string>>();
    static readonly Queue<string> history=new Queue<string>();
    static readonly Regex words=new Regex(@"[\p{L}\p{N}]+(?:['’][\p{L}]+)?");
    static readonly Regex avoid=new Regex(@"\b(assistant|chatgpt|system|punchline|prompt|setup|joke here|nina|jason|lucia|mission|heist|spoiler|objective|glitch|algorithm|vibes|chaos|plot twist|cue laughter|ba dum|lol|lmao|ai|http\w*)\b",RegexOptions.IgnoreCase);
    static readonly string[] leads=starts.Values.SelectMany(x=>x).Select(x=>Key(x.Split('|')[0])+" ").ToArray();
    static string Key(string text){return string.Join(" ",words.Matches(text.Replace('’','\'').ToLowerInvariant()).Cast<Match>().Select(x=>x.Value));}
    internal static bool Similar(string a,string b){
        a=Key(a); b=Key(b);if(a==b)return true;
        var x=new HashSet<string>(a.Split(' '));var y=new HashSet<string>(b.Split(' '));
        return x.Count>=3 && y.Count>=3 && x.Intersect(y).Count()*5>=4*Math.Max(x.Count,y.Count);
    }
    static readonly Dictionary<string,HashSet<string>> recentPrompts=new Dictionary<string,HashSet<string>>();
    internal static bool Theme(string topic){return topic!=null && starts.ContainsKey(topic);}
    internal static string[] Draw(string topic){
        lock(gate){
            if(!starts.ContainsKey(topic))throw new InvalidDataException("Pick a writing theme.");
            Queue<string> q;
            if(!bags.TryGetValue(topic,out q)||q.Count<4){
                HashSet<string> last;
                if(!recentPrompts.TryGetValue(topic,out last))last=new HashSet<string>();
                bags[topic]=q=new Queue<string>(starts[topic].OrderBy(x=>last.Contains(x)?1:0).ThenBy(x=>random.Next()));
            }
            var deal=Enumerable.Range(0,4).Select(i=>q.Dequeue()).ToArray();
            recentPrompts[topic]=new HashSet<string>(deal);
            return deal;
        }
    }
    internal static int Score(string start,string tail){
        if(string.IsNullOrWhiteSpace(tail)||tail.Length>90||tail!=tail.Trim()||tail.Any(c=>char.IsControl(c)))return -1;
        var line=start+" "+tail;
        if(line.Length>180||words.Matches(line).Count>23||avoid.IsMatch(tail)||
            !Regex.IsMatch(tail,@"^[\p{L}][\p{L} ',.?!’\-—]*[.?!]$")||Regex.IsMatch(tail,@"[?!.,]{2}|(.)\1\1|\b(\w+)\s+\2\b",RegexOptions.IgnoreCase))return -1;
        var w=Key(tail).Split(' ');
        if(w.Length<3||w.Length>12||w.Distinct().Count()<3||Similar(start,tail)||Key(tail).Contains(Key(start)))return -1;
        if(Regex.IsMatch(Key(tail),@"\b(that's funny|just kidding|who knew|here we go again|just like that|you know what they say|hilarious|i guess|oh well|isn't that funny|and|or|the|to|but|a|my|your)$"))return -1;
        return (w.Length>=4&&w.Length<=9?4:1)+(char.IsUpper(tail[0])?1:0)
            +(Regex.IsMatch(tail,@"\b(I|my|me|we|you|your|I'll|I've|I'm)\b",RegexOptions.IgnoreCase)?2:0)
            +(w.Last().Length>=4?1:0);
    }
    static readonly HashSet<string> stop=new HashSet<string>("that this when them then yours your what with from they they’re mine some would have we're just it's that's there time like after before getting myself".Split(' '));
    static IEnumerable<string> Hooks(string s){
        return Key(s).Split(' ').Where(w=>w.Length>=4&&w!="over"&&!stop.Contains(w)).Select(w=>w.Substring(0,4)).Distinct();
    }
    // Require a concrete connection to the editor's ending. Shared filler
    // and a repeated premise alone are poor evidence for a usable twist.
    static readonly Regex filler=new Regex(@"\b(if you know you know|if you know what i mean|guess what|turns out that|classic me|happens to the best|now that's what i call|don't ask|what could go wrong|what a surprise|i blame|call that a win|well that escalated|literally me|for the win|just another day|living the dream|story of my life|only in vice city|now that's funny|soundtrack of my life|can't make this up|nailed it|plot twist|awkward silence|laughs|cut to|ba dum|moral of the story|radio magic|worth it|good luck with that|no comment)\b",RegexOptions.IgnoreCase);
    static readonly HashSet<string> weak=new HashSet<string>("have ever they your just this that abou agai afte ther them then what when only whic like thin very some woul coul shou make made more stil back real keep you' he'l she' they apar said last much befo had' righ".Split(' '));
    static IEnumerable<string> Anchor(string text){return Hooks(text).Where(x=>!weak.Contains(x));}
    static readonly string[] groups=new[]{
        "invo bill sala wage over pays cash pric hour", "ring phon dial call voic mess text", "sing micr harm chor drum band solo tune vers guit musi",
        "mete park tick fine coin chan rece", "driv cabb taxi fare pass lift", "ligh flas patr poli sire blue",
        "cloc seco minu time hour watc", "ferr boat yach dock mari ship capt", "dinn menu orde wait food chef take",
        "rent land leas flat ceil hous", "post lett mail addr stam", "rain fore weat fogg visi mist", "marr wedd brid ring enga groo"
    };
    static bool Linked(IEnumerable<string> a,IEnumerable<string> b){
        foreach(string group in groups){
            var items=group.Split(' ');
            if(items.Intersect(a).Any()&&items.Intersect(b).Any())return true;
        }
        return false;
    }
    static bool SameBeat(string a,string b){
        if(Similar(a,b))return true;
        var x=Key(a).Split(' ');var y=Key(b).Split(' ');
        if(x.Length<4 || y.Length<4)return false;
        return x.Skip(x.Length-3).SequenceEqual(y.Skip(y.Length-3)) ||
            (Anchor(a).Count()>=3 && Anchor(a).Intersect(Anchor(b)).Count()>=Math.Max(3,Math.Max(Anchor(a).Count(),Anchor(b).Count())-1));
    }
    internal static int Evaluate(string start,string seed,string tail){
        int score=Score(start,tail);
        if(score<4 || Similar(seed,tail) || filler.IsMatch(Key(tail)))return -1;
        // Don't introduce a debt, a refund or a relationship out of nowhere.
        // The listener heard the lead, never the writer's cue or the rough idea.
        string lead=Key(start), ending=Key(tail);
        if(Regex.IsMatch(ending,@"\b(fiver|tenner|refund|owe|owes|pay up|deposit|money back)\b") &&
           !Regex.IsMatch(lead,@"\b(bet|wager|paid|promised|bill|ticket|bought|price|rent|sent|order|money|receipt|cost|deposit)\b"))return -1;
        if(Regex.IsMatch(ending,@"^(invoice for|pay me for|sorry i can't|tell the band to stop|please try again)\b"))return -1;
        if(Regex.IsMatch(ending,@"\b(marriage|married|divorce|wedding)\b") &&
           !Regex.IsMatch(lead,@"\b(date|relationship|heart|proposal|proposed|wedding|love|ring|engaged|partner|husband|wife)\b"))return -1;
        if(Key(tail).Split(' ').Length<4||Regex.IsMatch(tail,@"\b(rough|ending|darling|example|listener|setup|replace|write|first person|comedy|twist|full sentence)\b",RegexOptions.IgnoreCase))return -1;
        var anchors=Anchor(seed).Except(Anchor(start)).ToArray();
        var punch=Anchor(tail).ToArray();
        int matches=anchors.Intersect(punch).Count();
        int echoed=Anchor(start).Intersect(punch).Count();
        if((matches==0&&!Linked(anchors,punch)) || echoed>1 || !punch.Except(Anchor(start)).Except(anchors).Any())return -1;
        if(Regex.IsMatch(Key(tail),@"\b(from|your|like|my|just|our|of|about|because|when|with|at|into|i|we|if|than)$"))return -1;
        return score + Math.Min(2,matches)*2 - echoed;
    }
    internal static string[] Rank(string[] cards,string[] tails,bool remember){
        if(cards==null||tails==null||cards.Length!=4||tails.Length!=4)throw new InvalidDataException();
        var rows=cards.Select((c,i)=>new{start=c.Split('|')[0],seed=c.Split('|')[1],tail=tails[i]})
            .Select(x=>new{x.start,x.tail,score=Evaluate(x.start,x.seed,x.tail)}).Where(x=>x.score>=0)
            .OrderByDescending(x=>x.score);
        var chosen=new List<string>();var ends=new List<string>();
        lock(gate){
            foreach(var r in rows){
                if(ends.Any(x=>SameBeat(x,r.tail))||(remember&&history.Any(x=>SameBeat(x,r.tail))))continue;
                ends.Add(r.tail);
                chosen.Add(r.start+" "+char.ToUpperInvariant(r.tail[0])+r.tail.Substring(1));
                if(chosen.Count==3)break;
            }
            if(remember)foreach(var s in ends){history.Enqueue(s);if(history.Count>72)history.Dequeue();}
        }
        return chosen.ToArray();
    }
    public sealed class Envelope {public string response{get;set;} public int eval_count{get;set;} public int prompt_eval_count{get;set;}}
    internal static bool GameRunning(){
        var games=System.Diagnostics.Process.GetProcessesByName("vodka-continued");
        foreach(var game in games)game.Dispose();
        return games.Length>0;
    }
    internal static bool UseLarge(string folder){
        try{
            var f=Path.Combine(folder,"drafts","large.txt");
            Session.CheckLocal(f);
            return File.Exists(f)&&new FileInfo(f).Length<16&&File.ReadAllText(f).Trim()=="on";
        }catch{return false;}
    }
    internal static string[] Ideas(string topic){
        return Draw(topic).Select(x=>x.Replace("|"," ")).ToArray();
    }
    internal static bool IsCard(string line){
        return starts.Values.SelectMany(rows=>rows).Any(c=>c.Replace("|"," ")==line);
    }
    internal static string[] Resolve(string[] cards,string[] ends,string[] votes,bool remember){
        if(votes==null||votes.Length!=4||ends==null||ends.Length!=4||cards==null||cards.Length!=4)
            throw new InvalidDataException();
        var approved=ends.Select((v,i)=>votes[i]=="pick"?v:null).ToArray();
        var tried=Rank(cards,approved,remember);
        if(tried.Length>0)return tried;
        // Only vetted card text is eligible as the alternate. Never play,
        // publish, or save to the game automatically.
        var choices=cards.Select(c=>c.Replace("|"," ")).Where(IsCard).ToArray();
        lock(gate){
            var keep=choices.Where(c=>!remember||!history.Any(x=>SameBeat(x,c))).Take(2).ToArray();
            if(remember)foreach(var c in keep){history.Enqueue(c);if(history.Count>72)history.Dequeue();}
            return keep;
        }
    }
    internal static string[] FreshCards(string topic,IEnumerable<string> earlier){
        if(earlier==null)return Draw(topic);
        var saved=new HashSet<string>(earlier.Select(x=>Key(x)+" "),StringComparer.Ordinal);
        var pool=new List<string>();
        // A full shuffle bag is 12 cards. Spend no GPU time repeating a
        // completely exhausted theme. Never forward the comparison data.
        for(int i=0;i<5;i++){
            foreach(var card in Draw(topic))if(!pool.Contains(card))pool.Add(card);
            var fresh=pool.Where(c=>!saved.Any(s=>s.StartsWith(Key(c.Split('|')[0])+" ",StringComparison.Ordinal))).ToList();
            if(fresh.Count>=4||pool.Count==starts[topic].Length||i==4)
                return fresh.Count==0?new string[0]:fresh.Concat(pool.Except(fresh)).Take(4).ToArray();
        }
        return new string[0];
    }
    public static string[] Generate(string topic,IEnumerable<string> earlier=null){
        if(!Theme(topic))throw new InvalidDataException("Pick a theme.");
        if(GameRunning())throw new InvalidOperationException("Close the game before writing.");
        var modelName=UseLarge(AppDomain.CurrentDomain.BaseDirectory)?"qwen3.8:27b":"qwen3.5:4b";
        var cards=FreshCards(topic,earlier);
        if(cards.Length==0)return new string[0];
        // Only these fixed cards go to the local process. Never include a
        // log line, artist, song title, playlist, player ID or other input.
        var prompt=Prompt(topic,cards);
        if(GameRunning())throw new InvalidOperationException("Game started. Writing stopped.");
        var tails=Ask(modelName,prompt,false);
        var candidates=cards.Select((c,i)=>new {p=c.Split('|'),tail=tails[i],i=i})
            .Where(x=>Evaluate(x.p[0],x.p[1],x.tail)>=0).ToArray();
        if(candidates.Length==0)return Resolve(cards,tails,new string[4],true);
        if(GameRunning())throw new InvalidOperationException("Game started. Writing stopped.");
        var review="You are editing DJ Nina on Vice Air. The radio cue is "+topic+". A listener hears only the setup and the new ending. Ignore the original for the first check: would a listener understand why this specific ending follows from the setup? Reject unseen bets, unexplained money, absent characters, vague one-liners and missing context. Then vote pick ONLY if this new joke is clearly funnier than the complete original. Reject dangling pronouns, physical nonsense, mismatched people, mixed metaphors, flat statements, repeats and forced puns. If unsure or missing, vote pass. Return only four votes A B C D.\n"+
            string.Join("\n",candidates.Select(x=>"ABCD"[x.i]+". Setup: "+x.p[0]+" Original: "+x.p[1]+" Candidate: "+x.tail));
        var votes=Ask(modelName,review,true);
        return Resolve(cards,tails,votes,true);
    }
    static string[] Ask(string modelName,string prompt,bool review){
        var keys=new[]{"A","B","C","D"};
        var schema=new{type="object",properties=keys.ToDictionary(k=>k,k=>review?
            (object)new{type="string",@enum=new[]{"pick","pass"}}:new{type="string"}),required=keys,additionalProperties=false};
        var payload=new{model=modelName,stream=false,think=false,format=schema,keep_alive=review?"0s":"8s",
            options=new{temperature=review?.1:.82,num_predict=review?64:212,num_ctx=2048},prompt=prompt};
        var ser=new JavaScriptSerializer{MaxJsonLength=32768};
        var data=Encoding.UTF8.GetBytes(ser.Serialize(payload));
        var request=(HttpWebRequest)WebRequest.Create("http://127.0.0.1:11434/api/generate");
        request.Proxy=null;request.AllowAutoRedirect=false;request.UseDefaultCredentials=false;
        request.Timeout=request.ReadWriteTimeout=90000;request.Method="POST";request.ContentType="application/json";
        request.ContentLength=data.Length;
        using(var s=request.GetRequestStream())s.Write(data,0,data.Length);
        using(var reply=(HttpWebResponse)request.GetResponse()){
            if(reply.StatusCode!=HttpStatusCode.OK)throw new InvalidDataException();
            using(var reader=new StreamReader(reply.GetResponseStream(),Encoding.UTF8)){
                char[] buffer=new char[32769];int n=reader.ReadBlock(buffer,0,buffer.Length);
                if(n==buffer.Length)throw new InvalidDataException();
                var result=ser.Deserialize<Envelope>(new string(buffer,0,n));
                var map=ser.Deserialize<Dictionary<string,string>>(result.response);var tails=keys.Select(k=>map[k]).ToArray();
                return tails;
            }
        }
    }
}
