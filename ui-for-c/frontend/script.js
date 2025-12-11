document.getElementById("runBtn").addEventListener("click", function () {

    const scenario = document.getElementById("scenario").value;
    const failed = document.getElementById("failedNodes").value.trim();

    let production = {};
    const ptxt = document.getElementById("prodJson").value.trim();

    if (ptxt) {
        try {
            production = JSON.parse(ptxt);
        } catch (e) {
            document.getElementById("output").textContent = "Invalid JSON!";
            return;
        }
    }

    fetch("/run", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
            scenario: scenario,
            failed: failed,
            production: production
        })
    })
    .then(res => res.json())
    .then(data => {

        if (data.error)
            document.getElementById("output").textContent = data.error;
        else
            document.getElementById("output").textContent = data.output;

        // -------------------------
        // Build Graph Data
        // -------------------------

        const failedList = failed.split(",").map(x => x.trim());

        const nodes = [
            { id: "China" },
            { id: "USA" },
            { id: "Australia" },
            { id: "Brazil" },
            { id: "India" },
            { id: "Neodymium" },
            { id: "NdFeB Magnet" },
            { id: "EV Industry" },
            { id: "Electric Car" }
        ];

        const edges = [
            { source: "China", target: "Neodymium" },
            { source: "USA", target: "Neodymium" },
            { source: "Australia", target: "Neodymium" },
            { source: "Brazil", target: "Neodymium" },
            { source: "India", target: "Neodymium" },
            { source: "Neodymium", target: "NdFeB Magnet" },
            { source: "NdFeB Magnet", target: "EV Industry" },
            { source: "EV Industry", target: "Electric Car" }
        ];

        drawGraph(nodes, edges, failedList);
    })
    .catch(err => {
        document.getElementById("output").textContent = "Request failed:\n" + err;
    });
});


/* ----------------------------------
   D3 GRAPH VISUALIZATION
---------------------------------- */

function drawGraph(nodes, edges, failedList) {

    document.getElementById("graph").innerHTML = "";

    const width = document.getElementById("graph").clientWidth;
    const height = 500;

    const svg = d3.select("#graph")
        .append("svg")
        .attr("width", width)
        .attr("height", height);

    const simulation = d3.forceSimulation(nodes)
        .force("link", d3.forceLink(edges).id(d => d.id).distance(140))
        .force("charge", d3.forceManyBody().strength(-500))
        .force("center", d3.forceCenter(width / 2, height / 2));

    const link = svg.append("g")
        .selectAll("line")
        .data(edges)
        .enter().append("line")
        .attr("stroke", "#777")
        .attr("stroke-width", 2);

    const node = svg.append("g")
        .selectAll("circle")
        .data(nodes)
        .enter().append("circle")
        .attr("r", 18)
        .attr("fill", d => failedList.includes(d.id) ? "red" : "steelblue")
        .call(drag(simulation));

    const label = svg.append("g")
        .selectAll("text")
        .data(nodes)
        .enter().append("text")
        .text(d => d.id)
        .attr("dx", 22)
        .attr("dy", 5)
        .attr("font-size", "13px");

    simulation.on("tick", () => {
        link
            .attr("x1", d => d.source.x)
            .attr("y1", d => d.source.y)
            .attr("x2", d => d.target.x)
            .attr("y2", d => d.target.y);

        node
            .attr("cx", d => d.x)
            .attr("cy", d => d.y);

        label
            .attr("x", d => d.x)
            .attr("y", d => d.y);
    });

    function drag(sim) {
        function dragStart(event, d) {
            if (!event.active) sim.alphaTarget(0.3).restart();
            d.fx = d.x;
            d.fy = d.y;
        }
        function dragging(event, d) {
            d.fx = event.x;
            d.fy = event.y;
        }
        function dragEnd(event, d) {
            if (!event.active) sim.alphaTarget(0);
            d.fx = null;
            d.fy = null;
        }
        return d3.drag()
            .on("start", dragStart)
            .on("drag", dragging)
            .on("end", dragEnd);
    }
}
