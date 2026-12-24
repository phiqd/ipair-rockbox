// Draws the icons of icons.json as PNG files for mkart.py (needs playwright)
const {chromium}=require('playwright'),fs=require('fs');(async()=>{const b=await chromium.launch(),p=await b.newPage({viewport:{width:768,height:768}});
const ic=JSON.parse(fs.readFileSync(__dirname+'/icons.json'));fs.mkdirSync(__dirname+'/ic',{recursive:true});
for(const w of [2,2.6])for(const k in ic){await p.setContent(`<body style="margin:0;background:#fff"><svg width=768 height=768 viewBox="0 0 24 24" fill=none stroke=#000 stroke-width=${w} stroke-linecap=round stroke-linejoin=round>${ic[k]}</svg>`);await p.screenshot({path:`${__dirname}/ic/${k}_${w}.png`});}
await b.close();})()
