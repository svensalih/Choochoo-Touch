import {readFileSync} from "node:fs";
import {createInterface} from "node:readline";
import {runInNewContext} from "node:vm";
import assert from "node:assert/strict";
const html=readFileSync(new URL("./model.html",import.meta.url),"utf8");
const levels=runInNewContext(html.match(/<script id="math">([\s\S]*?)<\/script>/)[1]+"\nlevels");
let count=0;
for await(const line of createInterface({input:process.stdin})){
  const [period,mask,depth,heal,...values]=line.split(" ").map(Number);
  const result=[0,1,2].flatMap(c=>Array.from(levels(period,mask,depth,heal,c)));
  assert.deepEqual(result,values, [period,mask,depth,heal].join(" "));
  count++;
}
assert.equal(count,3*256*6*5);
console.log(count,"cases agree across all three clocks and eight positions.");
