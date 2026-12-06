/* SIOMS Web SPA (plain ES6+, fetch against /api) */
const state = {
  token: localStorage.getItem("sioms_token") || "",
  user: null,
  config: { defaultGstBps: 1800, defaultDiscountBps: 0 },
  currentPage: "dashboard",
  chart: null,
  salesBuilderItems: [],
  poBuilderItems: []
};

const NAV_ITEMS = [
  { id: "dashboard", label: "Dashboard", adminOnly: false },
  { id: "products", label: "Products", adminOnly: false },
  { id: "suppliers", label: "Suppliers", adminOnly: true },
  { id: "customers", label: "Customers", adminOnly: false },
  { id: "inventory", label: "Inventory & Movements", adminOnly: false },
  { id: "purchase-orders", label: "Purchase Orders", adminOnly: true },
  { id: "sales-orders", label: "Sales Orders", adminOnly: false },
  { id: "invoices", label: "Invoices & Payments", adminOnly: false },
  { id: "alerts", label: "Stock Alerts", adminOnly: false },
  { id: "reports", label: "Reports", adminOnly: false },
  { id: "users", label: "Users", adminOnly: true },
  { id: "audit", label: "Audit Log", adminOnly: true }
];

function isAdmin() {
  return state.user && state.user.role === "Administrator";
}

function escapeHtml(value) {
  return String(value ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function formatMoney(paise) {
  const num = Number(paise || 0);
  const neg = num < 0;
  const abs = Math.abs(num);
  const rupees = Math.floor(abs / 100);
  const rem = String(abs % 100).padStart(2, "0");
  return `${neg ? "-" : ""}Rs. ${rupees.toLocaleString("en-US")}.${rem}`;
}

function rupeesToPaise(val) {
  const cleaned = String(val || "").trim();
  if (!/^\d+(\.\d{1,2})?$/.test(cleaned)) {
    throw new Error("Enter a valid non-negative rupee amount (max 2 decimals).");
  }
  const [w, f = ""] = cleaned.split(".");
  return Number(w) * 100 + Number(f.padEnd(2, "0"));
}

function todayIso() {
  return new Date().toISOString().slice(0, 10);
}

function showToast(msg, type = "success") {
  const el = document.getElementById("global-toast");
  el.textContent = msg;
  el.className = `alert ${type === "error" ? "alert-error" : "alert-success"}`;
  el.classList.remove("hidden");
  clearTimeout(showToast._t);
  showToast._t = setTimeout(() => el.classList.add("hidden"), 5000);
}

function showAuthError(msg) {
  const el = document.getElementById("auth-alert");
  el.textContent = msg;
  el.className = "alert alert-error";
  el.classList.remove("hidden");
}

async function apiFetch(path, options = {}) {
  const headers = Object.assign({ "Content-Type": "application/json" }, options.headers || {});
  if (state.token) {
    headers["Authorization"] = `Bearer ${state.token}`;
  }
  const res = await fetch(`/api${path}`, Object.assign({}, options, { headers }));
  const text = await res.text();
  let data = {};
  try {
    data = text ? JSON.parse(text) : {};
  } catch {
    data = { error: text || "Invalid JSON response" };
  }
  if (!res.ok) {
    if (res.status === 401 && path !== "/login") {
      clearSession();
    }
    const err = new Error(data.error || `Request failed (${res.status})`);
    err.status = res.status;
    err.code = data.code || "";
    throw err;
  }
  return data;
}

function clearSession() {
  state.token = "";
  state.user = null;
  localStorage.removeItem("sioms_token");
  document.getElementById("app-shell").classList.add("hidden");
  document.getElementById("auth-view").classList.remove("hidden");
  document.getElementById("login-form").classList.remove("hidden");
  document.getElementById("force-password-form").classList.add("hidden");
}

function renderSidebar() {
  const nav = document.getElementById("nav-links");
  nav.innerHTML = "";
  NAV_ITEMS.filter((n) => !n.adminOnly || isAdmin()).forEach((item) => {
    const btn = document.createElement("button");
    btn.className = `nav-btn ${state.currentPage === item.id ? "active" : ""}`;
    btn.textContent = item.label;
    btn.onclick = () => {
      document.getElementById("sidebar").classList.remove("open");
      navigateTo(item.id);
    };
    nav.appendChild(btn);
  });
  document.getElementById("sidebar-user").textContent = state.user.username;
  document.getElementById("sidebar-role").textContent = state.user.role;
  document.getElementById("topbar-date").textContent = todayIso();
}

/* Reusable searchable / sortable / filterable / paginated table */
function mountDataTable(container, config) {
  const tableState = {
    query: "",
    filterVal: "",
    sortKey: config.defaultSortKey || "",
    sortDir: config.defaultSortDir || "asc",
    page: 1,
    pageSize: config.pageSize || 10
  };

  container.innerHTML = `
    <div class="table-toolbar">
      <input type="search" class="dt-search" placeholder="${escapeHtml(config.searchPlaceholder || "Search...")}" />
      ${config.filterOptions ? `
        <select class="dt-filter">
          <option value="">${escapeHtml(config.filterLabel || "All")}</option>
          ${config.filterOptions.map((o) => `<option value="${escapeHtml(o.value)}">${escapeHtml(o.label)}</option>`).join("")}
        </select>` : ""}
    </div>
    <div class="table-wrap">
      <table>
        <thead><tr></tr></thead>
        <tbody></tbody>
      </table>
    </div>
    <div class="pagination">
      <span class="dt-info muted"></span>
      <div class="row-actions">
        <button type="button" class="btn btn-secondary btn-sm dt-prev">Prev</button>
        <button type="button" class="btn btn-secondary btn-sm dt-next">Next</button>
      </div>
    </div>
  `;

  const searchInput = container.querySelector(".dt-search");
  const filterSelect = container.querySelector(".dt-filter");
  const theadRow = container.querySelector("thead tr");
  const tbody = container.querySelector("tbody");
  const infoEl = container.querySelector(".dt-info");
  const prevBtn = container.querySelector(".dt-prev");
  const nextBtn = container.querySelector(".dt-next");

  function draw() {
    let rows = config.rows.slice();
    if (tableState.query) {
      const q = tableState.query.toLowerCase();
      rows = rows.filter((r) => config.searchText(r).toLowerCase().includes(q));
    }
    if (tableState.filterVal && config.filterPredicate) {
      rows = rows.filter((r) => config.filterPredicate(r, tableState.filterVal));
    }
    if (tableState.sortKey) {
      const col = config.columns.find((c) => c.key === tableState.sortKey);
      if (col && col.sortValue) {
        rows.sort((a, b) => {
          const av = col.sortValue(a);
          const bv = col.sortValue(b);
          const cmp = av < bv ? -1 : av > bv ? 1 : 0;
          return tableState.sortDir === "asc" ? cmp : -cmp;
        });
      }
    }

    const totalPages = Math.max(1, Math.ceil(rows.length / tableState.pageSize));
    if (tableState.page > totalPages) tableState.page = totalPages;
    const start = (tableState.page - 1) * tableState.pageSize;
    const pageRows = rows.slice(start, start + tableState.pageSize);

    theadRow.innerHTML = config.columns
      .map((c) => {
        const arrow = tableState.sortKey === c.key ? (tableState.sortDir === "asc" ? " ▲" : " ▼") : "";
        return `<th class="${c.sortValue ? "sortable" : ""}" data-key="${escapeHtml(c.key)}">${escapeHtml(c.label)}${arrow}</th>`;
      })
      .join("");

    theadRow.querySelectorAll("th.sortable").forEach((th) => {
      th.onclick = () => {
        const key = th.dataset.key;
        if (tableState.sortKey === key) {
          tableState.sortDir = tableState.sortDir === "asc" ? "desc" : "asc";
        } else {
          tableState.sortKey = key;
          tableState.sortDir = "asc";
        }
        draw();
      };
    });

    if (pageRows.length === 0) {
      tbody.innerHTML = `<tr><td colspan="${config.columns.length}" class="muted">No matching records.</td></tr>`;
    } else {
      tbody.innerHTML = pageRows
        .map((r) => `<tr>${config.columns.map((c) => `<td>${c.render(r)}</td>`).join("")}</tr>`)
        .join("");
      if (config.onRowMount) config.onRowMount(tbody, pageRows);
    }

    infoEl.textContent = `Showing ${rows.length ? start + 1 : 0}-${start + pageRows.length} of ${rows.length} (Page ${tableState.page}/${totalPages})`;
    prevBtn.disabled = tableState.page <= 1;
    nextBtn.disabled = tableState.page >= totalPages;
  }

  searchInput.oninput = () => {
    tableState.query = searchInput.value.trim();
    tableState.page = 1;
    draw();
  };
  if (filterSelect) {
    filterSelect.onchange = () => {
      tableState.filterVal = filterSelect.value;
      tableState.page = 1;
      draw();
    };
  }
  prevBtn.onclick = () => {
    if (tableState.page > 1) {
      tableState.page--;
      draw();
    }
  };
  nextBtn.onclick = () => {
    tableState.page++;
    draw();
  };
  draw();
}

async function navigateTo(pageId) {
  state.currentPage = pageId;
  renderSidebar();
  const navMeta = NAV_ITEMS.find((n) => n.id === pageId);
  document.getElementById("page-title").textContent = navMeta ? navMeta.label : "SIOMS";
  const content = document.getElementById("page-content");
  content.innerHTML = `<div class="card muted">Loading...</div>`;
  try {
    switch (pageId) {
      case "dashboard": await renderDashboard(content); break;
      case "products": await renderProducts(content); break;
      case "suppliers": await renderSuppliers(content); break;
      case "customers": await renderCustomers(content); break;
      case "inventory": await renderInventory(content); break;
      case "purchase-orders": await renderPurchaseOrders(content); break;
      case "sales-orders": await renderSalesOrders(content); break;
      case "invoices": await renderInvoices(content); break;
      case "alerts": await renderAlerts(content); break;
      case "reports": await renderReports(content); break;
      case "users": await renderUsers(content); break;
      case "audit": await renderAudit(content); break;
      default: content.innerHTML = `<div class="card">Unknown page</div>`;
    }
  } catch (err) {
    content.innerHTML = `<div class="alert alert-error">${escapeHtml(err.message)}</div>`;
  }
}

/* 1. Dashboard */
async function renderDashboard(el) {
  const data = await apiFetch(`/reports/dashboard?date=${todayIso()}`);
  el.innerHTML = `
    <div class="kpi-grid">
      <div class="card">
        <div class="kpi-label">Today's Sales</div>
        <div class="kpi-value">${escapeHtml(data.todaySalesFormatted)}</div>
        <div class="muted">${data.todayOrderCount} confirmed order(s)</div>
      </div>
      <div class="card">
        <div class="kpi-label">Low / Out of Stock</div>
        <div class="kpi-value">${data.lowStockCount}</div>
        <div class="muted">${data.alertCount} total active alerts</div>
      </div>
      <div class="card">
        <div class="kpi-label">Pending Purchase Orders</div>
        <div class="kpi-value">${isAdmin() ? data.pendingPurchaseOrders : "—"}</div>
        <div class="muted">${isAdmin() ? "Draft / Placed / Partial" : "Admin scope"}</div>
      </div>
      <div class="card">
        <div class="kpi-label">Inventory Valuation</div>
        <div class="kpi-value">${escapeHtml(data.inventoryValueFormatted)}</div>
        <div class="muted">At batch/purchase cost</div>
      </div>
    </div>
    <div class="card">
      <h3>7-Day Net Revenue &amp; Gross Profit (Rs.)</h3>
      <div class="chart-box"><canvas id="sales-trend-chart"></canvas></div>
    </div>
  `;
  const canvas = document.getElementById("sales-trend-chart");
  if (typeof Chart !== "undefined" && canvas) {
    if (state.chart) state.chart.destroy();
    const labels = data.salesTrend7d.map((d) => d.date);
    const revenues = data.salesTrend7d.map((d) => Number(d.netRevenuePaise) / 100);
    const profits = data.salesTrend7d.map((d) => Number(d.grossProfitPaise) / 100);
    state.chart = new Chart(canvas, {
      type: "bar",
      data: {
        labels,
        datasets: [
          { label: "Net Sales (Rs.)", data: revenues, backgroundColor: "#450920" },
          { label: "COGS Gross Profit (Rs.)", data: profits, backgroundColor: "#287A50" }
        ]
      },
      options: { responsive: true, maintainAspectRatio: false }
    });
  } else if (canvas) {
    canvas.parentElement.innerHTML = `<p class="muted">Chart.js CDN unavailable offline. Latest day revenue: ${escapeHtml(data.todaySalesFormatted)}</p>`;
  }
}

/* 2. Products */
async function renderProducts(el) {
  const data = await apiFetch("/products");
  const categories = [...new Set(data.items.map((p) => p.category))].sort();
  el.innerHTML = `
    ${isAdmin() ? `
    <div class="card">
      <h3 id="prod-form-title">Add / Update Product</h3>
      <form id="prod-form" class="form-grid">
        <label><span>ID</span><input id="pf-id" required placeholder="P1031" /></label>
        <label><span>Type</span>
          <select id="pf-type">
            <option value="General">General</option>
            <option value="Electronic">Electronic</option>
            <option value="Perishable">Perishable</option>
          </select>
        </label>
        <label><span>Name</span><input id="pf-name" required /></label>
        <label><span>Category</span><input id="pf-cat" required /></label>
        <label><span>Purchase Price (Rs.)</span><input id="pf-buy" required placeholder="100.00" /></label>
        <label><span>Selling Price (Rs.)</span><input id="pf-sell" required placeholder="150.00" /></label>
        <label><span>Quantity</span><input id="pf-qty" type="number" min="0" value="0" required /></label>
        <label><span>Min Stock</span><input id="pf-min" type="number" min="0" value="5" required /></label>
        <label><span>Warranty (mo) / Shelf (d)</span><input id="pf-extra" type="number" min="0" value="12" /></label>
        <div class="row-actions">
          <button type="submit" class="btn btn-primary">Save Product</button>
          <button type="button" id="pf-clear" class="btn btn-secondary">Clear</button>
        </div>
      </form>
    </div>` : ""}
    <div class="card">
      <h3>Product Catalog</h3>
      <div id="prod-table"></div>
    </div>
  `;

  let editing = false;
  if (isAdmin()) {
    const form = document.getElementById("prod-form");
    document.getElementById("pf-clear").onclick = () => {
      editing = false;
      form.reset();
      document.getElementById("pf-id").disabled = false;
    };
    form.onsubmit = async (e) => {
      e.preventDefault();
      try {
        const type = document.getElementById("pf-type").value;
        const extra = Number(document.getElementById("pf-extra").value || 0);
        const payload = {
          id: document.getElementById("pf-id").value.trim(),
          type,
          name: document.getElementById("pf-name").value.trim(),
          category: document.getElementById("pf-cat").value.trim(),
          purchasePricePaise: rupeesToPaise(document.getElementById("pf-buy").value),
          sellingPricePaise: rupeesToPaise(document.getElementById("pf-sell").value),
          quantity: Number(document.getElementById("pf-qty").value),
          minStockLevel: Number(document.getElementById("pf-min").value),
          warrantyMonths: type === "Electronic" ? extra : 0,
          shelfLifeDays: type === "Perishable" ? Math.max(1, extra) : 0
        };
        if (editing) {
          await apiFetch(`/products/${encodeURIComponent(payload.id)}`, {
            method: "PUT",
            body: JSON.stringify(payload)
          });
          showToast(`Product ${payload.id} updated.`);
        } else {
          await apiFetch("/products", { method: "POST", body: JSON.stringify(payload) });
          showToast(`Product ${payload.id} created.`);
        }
        await renderProducts(el);
      } catch (err) {
        showToast(err.message, "error");
      }
    };
  }

  mountDataTable(document.getElementById("prod-table"), {
    rows: data.items,
    searchPlaceholder: "Search ID or product name...",
    searchText: (p) => `${p.id} ${p.name} ${p.category}`,
    filterLabel: "All Categories",
    filterOptions: categories.map((c) => ({ value: c, label: c })),
    filterPredicate: (p, v) => p.category === v,
    columns: [
      { key: "id", label: "ID", sortValue: (p) => p.id, render: (p) => `<strong>${escapeHtml(p.id)}</strong>` },
      { key: "name", label: "Name", sortValue: (p) => p.name, render: (p) => escapeHtml(p.name) },
      { key: "type", label: "Type", sortValue: (p) => p.type, render: (p) => `<span class="badge">${escapeHtml(p.type)}</span>` },
      { key: "category", label: "Category", sortValue: (p) => p.category, render: (p) => escapeHtml(p.category) },
      { key: "sell", label: "Sell Price", sortValue: (p) => p.sellingPricePaise, render: (p) => escapeHtml(p.sellingPriceFormatted) },
      { key: "qty", label: "Stock", sortValue: (p) => p.quantity, render: (p) => p.quantity <= p.minStockLevel ? `<span class="badge badge-error">${p.quantity}</span>` : `${p.quantity}` },
      { key: "active", label: "Status", sortValue: (p) => (p.active ? 1 : 0), render: (p) => p.active ? `<span class="badge badge-success">Active</span>` : `<span class="badge">Inactive</span>` },
      ...(isAdmin() ? [{
        key: "actions", label: "Actions",
        render: (p) => `<div class="row-actions">
          <button class="btn btn-secondary btn-sm edit-prod" data-id="${escapeHtml(p.id)}">Edit</button>
          ${p.active ? `<button class="btn btn-danger btn-sm del-prod" data-id="${escapeHtml(p.id)}">Deactivate</button>` : ""}
        </div>`
      }] : [])
    ],
    onRowMount: (tbody, pageRows) => {
      if (!isAdmin()) return;
      tbody.querySelectorAll(".edit-prod").forEach((btn) => {
        btn.onclick = () => {
          const p = pageRows.find((x) => x.id === btn.dataset.id);
          if (!p) return;
          editing = true;
          document.getElementById("pf-id").value = p.id;
          document.getElementById("pf-id").disabled = true;
          document.getElementById("pf-type").value = p.type;
          document.getElementById("pf-name").value = p.name;
          document.getElementById("pf-cat").value = p.category;
          document.getElementById("pf-buy").value = (p.purchasePricePaise / 100).toFixed(2);
          document.getElementById("pf-sell").value = (p.sellingPricePaise / 100).toFixed(2);
          document.getElementById("pf-qty").value = p.quantity;
          document.getElementById("pf-min").value = p.minStockLevel;
          document.getElementById("pf-extra").value = p.type === "Electronic" ? p.warrantyMonths : p.shelfLifeDays;
        };
      });
      tbody.querySelectorAll(".del-prod").forEach((btn) => {
        btn.onclick = async () => {
          try {
            const res = await apiFetch(`/products/${encodeURIComponent(btn.dataset.id)}`, { method: "DELETE" });
            showToast(res.deleted ? `Deleted ${res.id}` : `Deactivated ${res.id}`);
            await renderProducts(el);
          } catch (err) {
            showToast(err.message, "error");
          }
        };
      });
    }
  });
}

/* 3. Suppliers (Admin) */
async function renderSuppliers(el) {
  const data = await apiFetch("/suppliers");
  el.innerHTML = `
    <div class="card">
      <h3>Add Supplier</h3>
      <form id="sup-form" class="form-grid">
        <label><span>ID</span><input id="sf-id" required placeholder="S1006" /></label>
        <label><span>Company</span><input id="sf-company" required /></label>
        <label><span>Contact</span><input id="sf-contact" /></label>
        <label><span>Phone</span><input id="sf-phone" /></label>
        <label><span>Email</span><input id="sf-email" /></label>
        <label><span>Address</span><input id="sf-addr" /></label>
        <button type="submit" class="btn btn-primary">Add Supplier</button>
      </form>
    </div>
    <div class="card"><h3>Suppliers</h3><div id="sup-table"></div></div>
  `;
  document.getElementById("sup-form").onsubmit = async (e) => {
    e.preventDefault();
    try {
      await apiFetch("/suppliers", {
        method: "POST",
        body: JSON.stringify({
          id: document.getElementById("sf-id").value.trim(),
          company: document.getElementById("sf-company").value.trim(),
          contactPerson: document.getElementById("sf-contact").value.trim(),
          phone: document.getElementById("sf-phone").value.trim(),
          email: document.getElementById("sf-email").value.trim(),
          address: document.getElementById("sf-addr").value.trim()
        })
      });
      showToast("Supplier saved.");
      await renderSuppliers(el);
    } catch (err) { showToast(err.message, "error"); }
  };
  mountDataTable(document.getElementById("sup-table"), {
    rows: data.items,
    searchPlaceholder: "Search suppliers...",
    searchText: (s) => `${s.id} ${s.company} ${s.contactPerson} ${s.phone}`,
    columns: [
      { key: "id", label: "ID", sortValue: (s) => s.id, render: (s) => `<strong>${escapeHtml(s.id)}</strong>` },
      { key: "company", label: "Company", sortValue: (s) => s.company, render: (s) => escapeHtml(s.company) },
      { key: "contact", label: "Contact", sortValue: (s) => s.contactPerson, render: (s) => escapeHtml(s.contactPerson) },
      { key: "phone", label: "Phone", render: (s) => escapeHtml(s.phone) },
      { key: "email", label: "Email", render: (s) => escapeHtml(s.email) }
    ]
  });
}

/* 4. Customers */
async function renderCustomers(el) {
  const data = await apiFetch("/customers");
  el.innerHTML = `
    <div class="card">
      <h3>Add Customer</h3>
      <form id="cust-form" class="form-grid">
        <label><span>ID</span><input id="cf-id" required placeholder="C1011" /></label>
        <label><span>Name</span><input id="cf-name" required /></label>
        <label><span>Phone</span><input id="cf-phone" /></label>
        <label><span>Email</span><input id="cf-email" /></label>
        <label><span>Address</span><input id="cf-addr" /></label>
        <button type="submit" class="btn btn-primary">Add Customer</button>
      </form>
    </div>
    <div class="card"><h3>Customers</h3><div id="cust-table"></div></div>
  `;
  document.getElementById("cust-form").onsubmit = async (e) => {
    e.preventDefault();
    try {
      await apiFetch("/customers", {
        method: "POST",
        body: JSON.stringify({
          id: document.getElementById("cf-id").value.trim(),
          name: document.getElementById("cf-name").value.trim(),
          phone: document.getElementById("cf-phone").value.trim(),
          email: document.getElementById("cf-email").value.trim(),
          address: document.getElementById("cf-addr").value.trim()
        })
      });
      showToast("Customer added.");
      await renderCustomers(el);
    } catch (err) { showToast(err.message, "error"); }
  };
  mountDataTable(document.getElementById("cust-table"), {
    rows: data.items,
    searchPlaceholder: "Search customers...",
    searchText: (c) => `${c.id} ${c.name} ${c.phone} ${c.email}`,
    columns: [
      { key: "id", label: "ID", sortValue: (c) => c.id, render: (c) => `<strong>${escapeHtml(c.id)}</strong>` },
      { key: "name", label: "Name", sortValue: (c) => c.name, render: (c) => escapeHtml(c.name) },
      { key: "phone", label: "Phone", render: (c) => escapeHtml(c.phone) },
      { key: "email", label: "Email", render: (c) => escapeHtml(c.email) },
      { key: "address", label: "Address", render: (c) => escapeHtml(c.address) }
    ]
  });
}

/* 5. Inventory & Movements */
async function renderInventory(el) {
  const [inv, movs] = await Promise.all([apiFetch("/inventory"), apiFetch("/inventory/movements")]);
  el.innerHTML = `
    ${isAdmin() ? `
    <div class="card">
      <h3>Record Damaged / Returned Stock</h3>
      <form id="inv-adj-form" class="form-grid">
        <label><span>Adjustment</span>
          <select id="ia-kind">
            <option value="damaged">Damaged (-)</option>
            <option value="returned">Returned (+)</option>
          </select>
        </label>
        <label><span>Product ID</span><input id="ia-pid" required placeholder="P1001" /></label>
        <label><span>Quantity</span><input id="ia-qty" type="number" min="1" required /></label>
        <label><span>Notes</span><input id="ia-notes" /></label>
        <button type="submit" class="btn btn-primary">Record Adjustment</button>
      </form>
    </div>` : ""}
    <div class="card"><h3>Active Batches (FEFO Order)</h3><div id="batch-table"></div></div>
    <div class="card"><h3>Stock Movement Ledger</h3><div id="mov-table"></div></div>
  `;
  if (isAdmin()) {
    document.getElementById("inv-adj-form").onsubmit = async (e) => {
      e.preventDefault();
      try {
        const kind = document.getElementById("ia-kind").value;
        await apiFetch(`/inventory/${kind}`, {
          method: "POST",
          body: JSON.stringify({
            productId: document.getElementById("ia-pid").value.trim(),
            quantity: Number(document.getElementById("ia-qty").value),
            notes: document.getElementById("ia-notes").value.trim()
          })
        });
        showToast("Inventory adjustment recorded.");
        await renderInventory(el);
      } catch (err) { showToast(err.message, "error"); }
    };
  }
  mountDataTable(document.getElementById("batch-table"), {
    rows: inv.batches,
    searchPlaceholder: "Search batches by product or batch ID...",
    searchText: (b) => `${b.batchId} ${b.productId} ${b.expiryDate}`,
    columns: [
      { key: "batchId", label: "Batch ID", sortValue: (b) => b.batchId, render: (b) => escapeHtml(b.batchId) },
      { key: "productId", label: "Product", sortValue: (b) => b.productId, render: (b) => escapeHtml(b.productId) },
      { key: "expiry", label: "Expiry", sortValue: (b) => b.expiryDate || "9999-99-99", render: (b) => escapeHtml(b.expiryDate || "N/A") },
      { key: "rem", label: "Remaining", sortValue: (b) => b.remainingQty, render: (b) => `${b.remainingQty} / ${b.initialQty}` },
      { key: "cost", label: "Unit Cost", sortValue: (b) => b.unitCostPaise, render: (b) => escapeHtml(b.unitCostFormatted) }
    ]
  });
  mountDataTable(document.getElementById("mov-table"), {
    rows: movs.items,
    searchPlaceholder: "Search movements...",
    searchText: (m) => `${m.movementId} ${m.productId} ${m.reason} ${m.referenceId}`,
    filterLabel: "All Reasons",
    filterOptions: ["Receipt", "Sale", "SaleCancelRestore", "Damaged", "Returned"].map((r) => ({ value: r, label: r })),
    filterPredicate: (m, v) => m.reason === v,
    columns: [
      { key: "id", label: "Movement", render: (m) => escapeHtml(m.movementId) },
      { key: "date", label: "Date", sortValue: (m) => m.date, render: (m) => escapeHtml(m.date) },
      { key: "pid", label: "Product", sortValue: (m) => m.productId, render: (m) => escapeHtml(m.productId) },
      { key: "delta", label: "Delta", sortValue: (m) => m.delta, render: (m) => m.delta > 0 ? `<span class="badge badge-success">+${m.delta}</span>` : `<span class="badge badge-error">${m.delta}</span>` },
      { key: "reason", label: "Reason", render: (m) => escapeHtml(m.reason) },
      { key: "ref", label: "Reference", render: (m) => escapeHtml(m.referenceId) }
    ]
  });
}

/* 6. Purchase Orders (Admin) */
async function renderPurchaseOrders(el) {
  const [poData, supData, prodData] = await Promise.all([
    apiFetch("/purchase-orders"),
    apiFetch("/suppliers"),
    apiFetch("/products?active=active")
  ]);
  if (state.poBuilderItems.length === 0 && prodData.items.length > 0) {
    const first = prodData.items[0];
    state.poBuilderItems.push({ productId: first.id, quantity: 10, unitPricePaise: first.purchasePricePaise });
  }

  el.innerHTML = `
    <div class="card">
      <h3>Create Purchase Order</h3>
      <form id="po-create-form" class="stack">
        <div class="form-grid">
          <label><span>PO ID</span><input id="po-id" required value="PO-${Date.now().toString().slice(-4)}" /></label>
          <label><span>Supplier</span>
            <select id="po-sup">
              ${supData.items.map((s) => `<option value="${escapeHtml(s.id)}">${escapeHtml(s.id)} - ${escapeHtml(s.company)}</option>`).join("")}
            </select>
          </label>
          <label><span>Notes</span><input id="po-notes" placeholder="Restock" /></label>
        </div>
        <div id="po-lines"></div>
        <div class="row-actions">
          <button type="button" id="po-add-line" class="btn btn-secondary btn-sm">+ Add Line Item</button>
          <button type="submit" class="btn btn-primary">Create &amp; Place PO</button>
        </div>
      </form>
    </div>
    <div id="po-receive-card" class="card hidden"></div>
    <div class="card"><h3>Purchase Orders</h3><div id="po-table"></div></div>
  `;

  function drawPoLines() {
    const box = document.getElementById("po-lines");
    box.innerHTML = state.poBuilderItems.map((line, idx) => `
      <div class="form-grid" style="margin-bottom:0.5rem;">
        <label><span>Product</span>
          <select class="po-l-prod" data-idx="${idx}">
            ${prodData.items.map((p) => `<option value="${escapeHtml(p.id)}" ${p.id === line.productId ? "selected" : ""}>${escapeHtml(p.id)} - ${escapeHtml(p.name)}</option>`).join("")}
          </select>
        </label>
        <label><span>Quantity</span><input type="number" min="1" class="po-l-qty" data-idx="${idx}" value="${line.quantity}" /></label>
        <label><span>Unit Cost (Rs.)</span><input type="text" class="po-l-cost" data-idx="${idx}" value="${(line.unitPricePaise / 100).toFixed(2)}" /></label>
        <button type="button" class="btn btn-danger btn-sm po-l-del" data-idx="${idx}">Remove</button>
      </div>
    `).join("");
    box.querySelectorAll(".po-l-prod").forEach((sel) => sel.onchange = () => {
      const idx = Number(sel.dataset.idx);
      const p = prodData.items.find((x) => x.id === sel.value);
      state.poBuilderItems[idx].productId = sel.value;
      if (p) state.poBuilderItems[idx].unitPricePaise = p.purchasePricePaise;
      drawPoLines();
    });
    box.querySelectorAll(".po-l-qty").forEach((inp) => inp.onchange = () => {
      state.poBuilderItems[Number(inp.dataset.idx)].quantity = Number(inp.value);
    });
    box.querySelectorAll(".po-l-cost").forEach((inp) => inp.onchange = () => {
      try { state.poBuilderItems[Number(inp.dataset.idx)].unitPricePaise = rupeesToPaise(inp.value); } catch {}
    });
    box.querySelectorAll(".po-l-del").forEach((btn) => btn.onclick = () => {
      state.poBuilderItems.splice(Number(btn.dataset.idx), 1);
      drawPoLines();
    });
  }
  drawPoLines();

  document.getElementById("po-add-line").onclick = () => {
    const p = prodData.items[0];
    if (p) state.poBuilderItems.push({ productId: p.id, quantity: 10, unitPricePaise: p.purchasePricePaise });
    drawPoLines();
  };

  document.getElementById("po-create-form").onsubmit = async (e) => {
    e.preventDefault();
    try {
      await apiFetch("/purchase-orders", {
        method: "POST",
        body: JSON.stringify({
          orderId: document.getElementById("po-id").value.trim(),
          supplierId: document.getElementById("po-sup").value,
          notes: document.getElementById("po-notes").value.trim(),
          items: state.poBuilderItems,
          placeImmediately: true
        })
      });
      state.poBuilderItems = [];
      showToast("Purchase order created & placed.");
      await renderPurchaseOrders(el);
    } catch (err) { showToast(err.message, "error"); }
  };

  mountDataTable(document.getElementById("po-table"), {
    rows: poData.items,
    searchPlaceholder: "Search PO ID or supplier...",
    searchText: (po) => `${po.orderId} ${po.supplierId} ${po.status}`,
    filterLabel: "All Statuses",
    filterOptions: ["Draft", "Placed", "PartiallyReceived", "Received", "Cancelled"].map((s) => ({ value: s, label: s })),
    filterPredicate: (po, v) => po.status === v,
    columns: [
      { key: "id", label: "PO ID", sortValue: (po) => po.orderId, render: (po) => `<strong>${escapeHtml(po.orderId)}</strong>` },
      { key: "sup", label: "Supplier", render: (po) => escapeHtml(po.supplierId) },
      { key: "date", label: "Date", sortValue: (po) => po.createdDate, render: (po) => escapeHtml(po.createdDate) },
      { key: "status", label: "Status", render: (po) => `<span class="badge">${escapeHtml(po.status)}</span>` },
      { key: "total", label: "Total", sortValue: (po) => po.totalPaise, render: (po) => escapeHtml(po.totalFormatted) },
      { key: "act", label: "Actions", render: (po) => `<div class="row-actions">
        ${po.status === "Draft" ? `<button class="btn btn-secondary btn-sm po-place" data-id="${escapeHtml(po.orderId)}">Place</button>` : ""}
        ${(po.status === "Placed" || po.status === "PartiallyReceived") ? `<button class="btn btn-primary btn-sm po-recv" data-id="${escapeHtml(po.orderId)}">Receive</button>` : ""}
        ${(po.status === "Draft" || po.status === "Placed") ? `<button class="btn btn-danger btn-sm po-cancel" data-id="${escapeHtml(po.orderId)}">Cancel</button>` : ""}
      </div>` }
    ],
    onRowMount: (tbody, pageRows) => {
      tbody.querySelectorAll(".po-place").forEach((b) => b.onclick = async () => {
        try { await apiFetch(`/purchase-orders/${encodeURIComponent(b.dataset.id)}/place`, { method: "POST", body: "{}" }); showToast("PO placed."); await renderPurchaseOrders(el); } catch (e) { showToast(e.message, "error"); }
      });
      tbody.querySelectorAll(".po-cancel").forEach((b) => b.onclick = async () => {
        try { await apiFetch(`/purchase-orders/${encodeURIComponent(b.dataset.id)}/cancel`, { method: "POST", body: "{}" }); showToast("PO cancelled."); await renderPurchaseOrders(el); } catch (e) { showToast(e.message, "error"); }
      });
      tbody.querySelectorAll(".po-recv").forEach((b) => b.onclick = () => {
        const po = pageRows.find((x) => x.orderId === b.dataset.id);
        if (!po) return;
        const card = document.getElementById("po-receive-card");
        card.classList.remove("hidden");
        const pendingItems = po.items.filter((i) => i.pendingQty > 0);
        card.innerHTML = `
          <h3>Receive Stock for ${escapeHtml(po.orderId)}</h3>
          <form id="po-recv-form" class="stack">
            ${pendingItems.map((it) => `
              <div class="form-grid">
                <div><strong>${escapeHtml(it.productId)}</strong> (${escapeHtml(it.productName)})<br><span class="muted">Pending: ${it.pendingQty}</span></div>
                <label><span>Receive Qty</span><input type="number" class="rc-qty" data-pid="${escapeHtml(it.productId)}" min="0" max="${it.pendingQty}" value="${it.pendingQty}" /></label>
                <label><span>Expiry (Perishables)</span><input type="date" class="rc-exp" data-pid="${escapeHtml(it.productId)}" /></label>
              </div>
            `).join("")}
            <div class="row-actions">
              <button type="submit" class="btn btn-success">Confirm Receipt</button>
              <button type="button" id="rc-close" class="btn btn-secondary">Close</button>
            </div>
          </form>
        `;
        document.getElementById("rc-close").onclick = () => card.classList.add("hidden");
        document.getElementById("po-recv-form").onsubmit = async (ev) => {
          ev.preventDefault();
          try {
            const items = [];
            card.querySelectorAll(".rc-qty").forEach((inp) => {
              const qty = Number(inp.value);
              const expEl = card.querySelector(`.rc-exp[data-pid="${inp.dataset.pid}"]`);
              if (qty > 0) items.push({ productId: inp.dataset.pid, quantity: qty, expiryDate: expEl ? expEl.value : "" });
            });
            await apiFetch(`/purchase-orders/${encodeURIComponent(po.orderId)}/receive`, {
              method: "POST",
              body: JSON.stringify({ items })
            });
            showToast(`Stock received for ${po.orderId}`);
            await renderPurchaseOrders(el);
          } catch (e) { showToast(e.message, "error"); }
        };
      });
    }
  });
}

/* 7. Sales Orders (Multi-Item Builder with Live Total) */
async function renderSalesOrders(el) {
  const [soData, custData, prodData] = await Promise.all([
    apiFetch("/sales-orders"),
    apiFetch("/customers"),
    apiFetch("/products?active=active")
  ]);
  if (state.salesBuilderItems.length === 0 && prodData.items.length > 0) {
    const p = prodData.items[0];
    state.salesBuilderItems.push({ productId: p.id, quantity: 1, unitPricePaise: p.sellingPricePaise, discountBps: 0, gstBps: state.config.defaultGstBps });
  }

  el.innerHTML = `
    <div class="card">
      <h3>Create Sales Order (Multi-Item Builder)</h3>
      <form id="so-create-form" class="stack">
        <div class="form-grid">
          <label><span>Sales Order ID</span><input id="so-id" required value="SO-${Date.now().toString().slice(-4)}" /></label>
          <label><span>Customer</span>
            <select id="so-cust">
              ${custData.items.map((c) => `<option value="${escapeHtml(c.id)}">${escapeHtml(c.id)} - ${escapeHtml(c.name)}</option>`).join("")}
            </select>
          </label>
          <label><span>Confirm Immediately?</span>
            <select id="so-confirm-now"><option value="true">Yes (Deduct Stock)</option><option value="false">No (Save Draft)</option></select>
          </label>
        </div>
        <div id="so-lines"></div>
        <div class="card" style="background:var(--bg-cream); margin-bottom:0.5rem;">
          <strong id="so-live-total">Live Total: Rs. 0.00</strong>
        </div>
        <div class="row-actions">
          <button type="button" id="so-add-line" class="btn btn-secondary btn-sm">+ Add Item</button>
          <button type="submit" class="btn btn-primary">Submit Sales Order</button>
        </div>
      </form>
    </div>
    <div class="card"><h3>Sales Orders</h3><div id="so-table"></div></div>
  `;

  function computeLiveTotals() {
    let grand = 0;
    let gstSum = 0;
    state.salesBuilderItems.forEach((l) => {
      const gross = l.unitPricePaise * l.quantity;
      const disc = Math.floor((gross * l.discountBps + 5000) / 10000);
      const net = gross - disc;
      const gst = Math.floor((net * l.gstBps + 5000) / 10000);
      gstSum += gst;
      grand += net + gst;
    });
    document.getElementById("so-live-total").textContent = `Live Payable Total: ${formatMoney(grand)} (incl. ${formatMoney(gstSum)} Edu. GST)`;
  }

  function drawSoLines() {
    const box = document.getElementById("so-lines");
    box.innerHTML = state.salesBuilderItems.map((line, idx) => `
      <div class="form-grid" style="margin-bottom:0.5rem;">
        <label><span>Product</span>
          <select class="so-l-prod" data-idx="${idx}">
            ${prodData.items.map((p) => `<option value="${escapeHtml(p.id)}" ${p.id === line.productId ? "selected" : ""}>${escapeHtml(p.id)} - ${escapeHtml(p.name)} (${escapeHtml(p.sellingPriceFormatted)}, Stock: ${p.quantity})</option>`).join("")}
          </select>
        </label>
        <label><span>Qty</span><input type="number" min="1" class="so-l-qty" data-idx="${idx}" value="${line.quantity}" /></label>
        <label><span>Discount %</span><input type="number" min="0" max="50" class="so-l-disc" data-idx="${idx}" value="${line.discountBps / 100}" /></label>
        <label><span>GST %</span><input type="number" min="0" max="28" class="so-l-gst" data-idx="${idx}" value="${line.gstBps / 100}" /></label>
        <button type="button" class="btn btn-danger btn-sm so-l-del" data-idx="${idx}">Remove</button>
      </div>
    `).join("");
    box.querySelectorAll(".so-l-prod").forEach((s) => s.onchange = () => {
      const idx = Number(s.dataset.idx);
      const p = prodData.items.find((x) => x.id === s.value);
      state.salesBuilderItems[idx].productId = s.value;
      if (p) state.salesBuilderItems[idx].unitPricePaise = p.sellingPricePaise;
      computeLiveTotals();
    });
    box.querySelectorAll(".so-l-qty").forEach((i) => i.oninput = () => {
      state.salesBuilderItems[Number(i.dataset.idx)].quantity = Math.max(1, Number(i.value || 1));
      computeLiveTotals();
    });
    box.querySelectorAll(".so-l-disc").forEach((i) => i.oninput = () => {
      state.salesBuilderItems[Number(i.dataset.idx)].discountBps = Math.max(0, Number(i.value || 0) * 100);
      computeLiveTotals();
    });
    box.querySelectorAll(".so-l-gst").forEach((i) => i.oninput = () => {
      state.salesBuilderItems[Number(i.dataset.idx)].gstBps = Math.max(0, Number(i.value || 0) * 100);
      computeLiveTotals();
    });
    box.querySelectorAll(".so-l-del").forEach((b) => b.onclick = () => {
      state.salesBuilderItems.splice(Number(b.dataset.idx), 1);
      drawSoLines();
    });
    computeLiveTotals();
  }
  drawSoLines();

  document.getElementById("so-add-line").onclick = () => {
    const p = prodData.items[0];
    if (p) state.salesBuilderItems.push({ productId: p.id, quantity: 1, unitPricePaise: p.sellingPricePaise, discountBps: 0, gstBps: state.config.defaultGstBps });
    drawSoLines();
  };

  document.getElementById("so-create-form").onsubmit = async (e) => {
    e.preventDefault();
    try {
      await apiFetch("/sales-orders", {
        method: "POST",
        body: JSON.stringify({
          orderId: document.getElementById("so-id").value.trim(),
          customerId: document.getElementById("so-cust").value,
          items: state.salesBuilderItems,
          confirmImmediately: document.getElementById("so-confirm-now").value === "true"
        })
      });
      state.salesBuilderItems = [];
      showToast("Sales order saved.");
      await renderSalesOrders(el);
    } catch (err) { showToast(err.message, "error"); }
  };

  mountDataTable(document.getElementById("so-table"), {
    rows: soData.items,
    searchPlaceholder: "Search SO ID, customer, user...",
    searchText: (o) => `${o.orderId} ${o.customerId} ${o.createdByUser} ${o.status}`,
    filterLabel: "All Statuses",
    filterOptions: ["Draft", "Confirmed", "Completed", "Cancelled"].map((s) => ({ value: s, label: s })),
    filterPredicate: (o, v) => o.status === v,
    columns: [
      { key: "id", label: "SO ID", sortValue: (o) => o.orderId, render: (o) => `<strong>${escapeHtml(o.orderId)}</strong>` },
      { key: "cust", label: "Customer", render: (o) => escapeHtml(o.customerId) },
      { key: "user", label: "By", render: (o) => escapeHtml(o.createdByUser) },
      { key: "date", label: "Date", sortValue: (o) => o.createdDate, render: (o) => escapeHtml(o.createdDate) },
      { key: "status", label: "Status", render: (o) => `<span class="badge">${escapeHtml(o.status)}</span>` },
      { key: "total", label: "Total", sortValue: (o) => o.totalPaise, render: (o) => escapeHtml(o.totalFormatted) },
      { key: "act", label: "Actions", render: (o) => `<div class="row-actions">
        ${o.status === "Draft" ? `<button class="btn btn-primary btn-sm so-conf" data-id="${escapeHtml(o.orderId)}">Confirm</button>` : ""}
        ${(o.status === "Draft" || o.status === "Confirmed") ? `<button class="btn btn-danger btn-sm so-canc" data-id="${escapeHtml(o.orderId)}">Cancel</button>` : ""}
        ${(o.status === "Confirmed" || o.status === "Completed") ? `<button class="btn btn-success btn-sm so-inv" data-id="${escapeHtml(o.orderId)}">Invoice</button>` : ""}
      </div>` }
    ],
    onRowMount: (tbody) => {
      tbody.querySelectorAll(".so-conf").forEach((b) => b.onclick = async () => {
        try { await apiFetch(`/sales-orders/${encodeURIComponent(b.dataset.id)}/confirm`, { method: "POST", body: "{}" }); showToast("Order confirmed & stock deducted."); await renderSalesOrders(el); } catch (e) { showToast(e.message, "error"); }
      });
      tbody.querySelectorAll(".so-canc").forEach((b) => b.onclick = async () => {
        try { await apiFetch(`/sales-orders/${encodeURIComponent(b.dataset.id)}/cancel`, { method: "POST", body: "{}" }); showToast("Order cancelled."); await renderSalesOrders(el); } catch (e) { showToast(e.message, "error"); }
      });
      tbody.querySelectorAll(".so-inv").forEach((b) => b.onclick = async () => {
        try {
          const inv = await apiFetch("/invoices", { method: "POST", body: JSON.stringify({ salesOrderId: b.dataset.id }) });
          showToast(`Invoice ready: ${inv.invoiceId}`);
          navigateTo("invoices");
        } catch (e) { showToast(e.message, "error"); }
      });
    }
  });
}

/* 8. Invoices & Printable View */
async function renderInvoices(el) {
  const data = await apiFetch("/invoices");
  el.innerHTML = `
    <div class="card no-print">
      <h3>Generate Invoice from Confirmed Sales Order</h3>
      <form id="inv-gen-form" class="form-grid">
        <label><span>Sales Order ID</span><input id="ig-so" required placeholder="SO-1001" /></label>
        <button type="submit" class="btn btn-primary">Generate / Fetch Invoice</button>
      </form>
    </div>
    <div id="invoice-detail-box" class="hidden"></div>
    <div class="card no-print"><h3>Invoices</h3><div id="inv-table"></div></div>
  `;

  async function openInvoice(invoiceId) {
    const inv = await apiFetch(`/invoices/${encodeURIComponent(invoiceId)}`);
    const box = document.getElementById("invoice-detail-box");
    box.classList.remove("hidden");
    box.innerHTML = `
      <div class="invoice-sheet card">
        <div class="invoice-header">
          <div>
            <span class="brand-badge">SIOMS INVOICE</span>
            <h3 style="margin:0.4rem 0 0;">${escapeHtml(inv.invoiceId)}</h3>
            <div class="muted">Issue Date: ${escapeHtml(inv.issueDate)} &middot; Sales Order: ${escapeHtml(inv.salesOrderId)}</div>
          </div>
          <div>
            <strong>Bill To:</strong> ${escapeHtml(inv.customer ? inv.customer.name : inv.customerId)}<br>
            <span class="muted">${escapeHtml(inv.customer ? inv.customer.address : "")} ${escapeHtml(inv.customer ? inv.customer.phone : "")}</span>
          </div>
        </div>
        <table>
          <thead><tr><th>Product</th><th>Qty</th><th>Unit</th><th>Disc</th><th>GST</th><th>Total</th></tr></thead>
          <tbody>
            ${(inv.items || []).map((it) => `<tr>
              <td>${escapeHtml(it.productName)} (${escapeHtml(it.productId)})</td>
              <td>${it.quantity}</td>
              <td>${escapeHtml(it.unitPriceFormatted)}</td>
              <td>-${formatMoney(it.discountPaise)}</td>
              <td>${formatMoney(it.gstPaise)}</td>
              <td><strong>${escapeHtml(it.totalFormatted)}</strong></td>
            </tr>`).join("")}
          </tbody>
        </table>
        <div style="margin-top:1rem; text-align:right;">
          <div>Subtotal: ${escapeHtml(inv.subtotalFormatted)}</div>
          <div>Discount: -${escapeHtml(inv.discountFormatted)}</div>
          <div>Educational GST: ${escapeHtml(inv.gstFormatted)}</div>
          <div style="font-size:1.15rem; font-weight:700; color:var(--primary);">Payable: ${escapeHtml(inv.totalFormatted)}</div>
          <div>Paid: ${escapeHtml(inv.paidFormatted)} &middot; Balance: <strong>${escapeHtml(inv.balanceFormatted)}</strong> [${escapeHtml(inv.status)}]</div>
          <div class="muted" style="font-size:0.78rem; margin-top:0.35rem;">* Educational GST demonstration only (non-statutory).</div>
        </div>
        <div class="row-actions no-print" style="margin-top:1rem;">
          <button type="button" id="inv-print-btn" class="btn btn-primary">Print Invoice</button>
          <button type="button" id="inv-close-btn" class="btn btn-secondary">Close Preview</button>
        </div>
        ${inv.balancePaise > 0 ? `
        <form id="inv-pay-form" class="form-grid no-print" style="margin-top:1rem; border-top:1px solid var(--border); padding-top:1rem;">
          <label><span>Amount (Rs.)</span><input id="ip-amt" required value="${(inv.balancePaise / 100).toFixed(2)}" /></label>
          <label><span>Method</span>
            <select id="ip-method"><option value="Cash">Cash</option><option value="UPI">UPI</option><option value="Card">Card</option></select>
          </label>
          <label><span>UPI ID / Last4</span><input id="ip-ref1" placeholder="shop@upi or 4242" /></label>
          <label><span>Txn / Auth Code</span><input id="ip-ref2" placeholder="Optional for Cash" /></label>
          <button type="submit" class="btn btn-success">Record Payment</button>
        </form>` : ""}
      </div>
    `;
    document.getElementById("inv-print-btn").onclick = () => window.print();
    document.getElementById("inv-close-btn").onclick = () => box.classList.add("hidden");
    const payForm = document.getElementById("inv-pay-form");
    if (payForm) {
      payForm.onsubmit = async (ev) => {
        ev.preventDefault();
        try {
          const method = document.getElementById("ip-method").value;
          const r1 = document.getElementById("ip-ref1").value.trim();
          const r2 = document.getElementById("ip-ref2").value.trim();
          await apiFetch(`/invoices/${encodeURIComponent(inv.invoiceId)}/payments`, {
            method: "POST",
            body: JSON.stringify({
              amountPaise: rupeesToPaise(document.getElementById("ip-amt").value),
              method,
              upiId: r1,
              txnRef: r2,
              last4Digits: r1,
              authCode: r2
            })
          });
          showToast("Payment recorded.");
          await renderInvoices(el);
          await openInvoice(inv.invoiceId);
        } catch (err) { showToast(err.message, "error"); }
      };
    }
  }

  document.getElementById("inv-gen-form").onsubmit = async (e) => {
    e.preventDefault();
    try {
      const inv = await apiFetch("/invoices", {
        method: "POST",
        body: JSON.stringify({ salesOrderId: document.getElementById("ig-so").value.trim() })
      });
      showToast(`Invoice ${inv.invoiceId} ready.`);
      await renderInvoices(el);
      await openInvoice(inv.invoiceId);
    } catch (err) { showToast(err.message, "error"); }
  };

  mountDataTable(document.getElementById("inv-table"), {
    rows: data.items,
    searchPlaceholder: "Search invoice or order ID...",
    searchText: (i) => `${i.invoiceId} ${i.salesOrderId} ${i.customerId} ${i.status}`,
    filterLabel: "All Statuses",
    filterOptions: ["Unpaid", "Partial", "Paid"].map((s) => ({ value: s, label: s })),
    filterPredicate: (i, v) => i.status === v,
    columns: [
      { key: "id", label: "Invoice", sortValue: (i) => i.invoiceId, render: (i) => `<strong>${escapeHtml(i.invoiceId)}</strong>` },
      { key: "so", label: "Sales Order", render: (i) => escapeHtml(i.salesOrderId) },
      { key: "date", label: "Date", sortValue: (i) => i.issueDate, render: (i) => escapeHtml(i.issueDate) },
      { key: "total", label: "Total", sortValue: (i) => i.totalPaise, render: (i) => escapeHtml(i.totalFormatted) },
      { key: "bal", label: "Balance", sortValue: (i) => i.balancePaise, render: (i) => escapeHtml(i.balanceFormatted) },
      { key: "status", label: "Status", render: (i) => `<span class="badge ${i.status === "Paid" ? "badge-success" : ""}">${escapeHtml(i.status)}</span>` },
      { key: "act", label: "View", render: (i) => `<button class="btn btn-primary btn-sm inv-open" data-id="${escapeHtml(i.invoiceId)}">View / Print / Pay</button>` }
    ],
    onRowMount: (tbody) => {
      tbody.querySelectorAll(".inv-open").forEach((b) => b.onclick = () => openInvoice(b.dataset.id));
    }
  });
}

/* 9. Alerts */
async function renderAlerts(el) {
  const data = await apiFetch(`/alerts?date=${todayIso()}`);
  el.innerHTML = `<div class="card"><h3>Smart Stock &amp; Expiry Alerts</h3><div id="alert-table"></div></div>`;
  mountDataTable(document.getElementById("alert-table"), {
    rows: data.items,
    searchPlaceholder: "Search alerts...",
    searchText: (a) => `${a.type} ${a.productId} ${a.productName} ${a.details}`,
    filterLabel: "All Alert Types",
    filterOptions: ["OUT_OF_STOCK", "LOW_STOCK", "EXPIRED", "EXPIRING_SOON", "HIGH_STOCK"].map((t) => ({ value: t, label: t })),
    filterPredicate: (a, v) => a.type === v,
    columns: [
      { key: "type", label: "Type", sortValue: (a) => a.type, render: (a) => `<span class="badge badge-error">${escapeHtml(a.type)}</span>` },
      { key: "pid", label: "Product", sortValue: (a) => a.productId, render: (a) => `${escapeHtml(a.productId)} - ${escapeHtml(a.productName)}` },
      { key: "qty", label: "Qty / Min", sortValue: (a) => a.currentQty, render: (a) => `${a.currentQty} / ${a.minStockLevel}` },
      { key: "rep", label: "Suggest Order", sortValue: (a) => a.suggestedReplenishment, render: (a) => a.suggestedReplenishment > 0 ? `+${a.suggestedReplenishment}` : "—" },
      { key: "det", label: "Details", render: (a) => escapeHtml(a.details) }
    ]
  });
}

/* 10. Reports */
async function renderReports(el) {
  const now = new Date();
  const [daily, monthly] = await Promise.all([
    apiFetch(`/reports/daily?date=${todayIso()}`),
    apiFetch(`/reports/monthly?year=${now.getFullYear()}&month=${now.getMonth() + 1}`)
  ]);
  let adminHtml = "";
  if (isAdmin()) {
    const [val, pur, perf] = await Promise.all([
      apiFetch("/reports/inventory-valuation"),
      apiFetch(`/reports/purchases?from=${todayIso().slice(0, 8)}01&to=${todayIso()}`),
      apiFetch("/reports/products?top=5")
    ]);
    adminHtml = `
      <div class="grid-2">
        <div class="card">
          <h3>Inventory Valuation (at Cost)</h3>
          <p>Active SKUs: <strong>${val.totalSkus}</strong> &middot; Total Units: <strong>${val.totalUnits}</strong></p>
          <p>Valuation: <strong>${escapeHtml(val.totalCostValueFormatted)}</strong></p>
        </div>
        <div class="card">
          <h3>Monthly Purchases</h3>
          <p>Orders: <strong>${pur.orderCount}</strong> &middot; Received Units: <strong>${pur.unitsReceived}</strong> / ${pur.unitsOrdered}</p>
          <p>Received Cost: <strong>${escapeHtml(pur.receivedCostFormatted)}</strong></p>
        </div>
      </div>
      <div class="grid-2">
        <div class="card">
          <h3>Top 5 Best-Selling Products</h3>
          <table><thead><tr><th>Product</th><th>Units</th><th>Net Rev</th></tr></thead><tbody>
            ${perf.bestSelling.map((s) => `<tr><td>${escapeHtml(s.productId)} - ${escapeHtml(s.productName)}</td><td>${s.unitsSold}</td><td>${escapeHtml(s.netRevenueFormatted)}</td></tr>`).join("")}
          </tbody></table>
        </div>
        <div class="card">
          <h3>Slow-Moving Products</h3>
          <table><thead><tr><th>Product</th><th>Units Sold</th></tr></thead><tbody>
            ${perf.slowMoving.map((s) => `<tr><td>${escapeHtml(s.productId)} - ${escapeHtml(s.productName)}</td><td>${s.unitsSold}</td></tr>`).join("")}
          </tbody></table>
        </div>
      </div>
    `;
  }

  el.innerHTML = `
    <div class="grid-2">
      <div class="card">
        <h3>Daily Sales &amp; COGS Profit (${escapeHtml(daily.date)})</h3>
        <p>Orders: <strong>${daily.orderCount}</strong> &middot; Units: <strong>${daily.unitsSold}</strong></p>
        <p>Net Revenue: <strong>${escapeHtml(daily.netRevenueFormatted)}</strong> &middot; COGS: <strong>${escapeHtml(daily.cogsFormatted)}</strong></p>
        <p>Gross Profit (COGS): <strong>${escapeHtml(daily.grossProfitFormatted)}</strong></p>
      </div>
      <div class="card">
        <h3>Monthly Sales &amp; COGS Profit (${monthly.year}-${String(monthly.month).padStart(2, "0")})</h3>
        <p>Orders: <strong>${monthly.orderCount}</strong> &middot; Units: <strong>${monthly.unitsSold}</strong></p>
        <p>Net Revenue: <strong>${escapeHtml(monthly.netRevenueFormatted)}</strong> &middot; COGS: <strong>${escapeHtml(monthly.cogsFormatted)}</strong></p>
        <p>Gross Profit (COGS): <strong>${escapeHtml(monthly.grossProfitFormatted)}</strong></p>
      </div>
    </div>
    ${adminHtml}
  `;
}

/* 11. Users (Admin) */
async function renderUsers(el) {
  const data = await apiFetch("/users");
  el.innerHTML = `
    <div class="card">
      <h3>Create User</h3>
      <form id="user-form" class="form-grid">
        <label><span>Username</span><input id="uf-name" required /></label>
        <label><span>Role</span>
          <select id="uf-role"><option value="SalesOperator">SalesOperator</option><option value="Administrator">Administrator</option></select>
        </label>
        <label><span>Password</span><input id="uf-pass" type="password" required /></label>
        <button type="submit" class="btn btn-primary">Create User</button>
      </form>
    </div>
    <div class="card"><h3>System Users</h3><div id="user-table"></div></div>
  `;
  document.getElementById("user-form").onsubmit = async (e) => {
    e.preventDefault();
    try {
      await apiFetch("/users", {
        method: "POST",
        body: JSON.stringify({
          username: document.getElementById("uf-name").value.trim(),
          role: document.getElementById("uf-role").value,
          password: document.getElementById("uf-pass").value
        })
      });
      showToast("User created.");
      await renderUsers(el);
    } catch (err) { showToast(err.message, "error"); }
  };
  mountDataTable(document.getElementById("user-table"), {
    rows: data.items,
    searchPlaceholder: "Search username...",
    searchText: (u) => `${u.username} ${u.role}`,
    columns: [
      { key: "username", label: "Username", sortValue: (u) => u.username, render: (u) => `<strong>${escapeHtml(u.username)}</strong>` },
      { key: "role", label: "Role", render: (u) => `<span class="badge">${escapeHtml(u.role)}</span>` },
      { key: "active", label: "Status", render: (u) => u.active ? `<span class="badge badge-success">Active</span>` : `<span class="badge badge-error">Inactive</span>` },
      { key: "act", label: "Actions", render: (u) => `<button class="btn btn-secondary btn-sm u-toggle" data-user="${escapeHtml(u.username)}" data-act="${!u.active}">${u.active ? "Deactivate" : "Activate"}</button>` }
    ],
    onRowMount: (tbody) => {
      tbody.querySelectorAll(".u-toggle").forEach((b) => b.onclick = async () => {
        try {
          await apiFetch(`/users/${encodeURIComponent(b.dataset.user)}/status`, {
            method: "POST",
            body: JSON.stringify({ active: b.dataset.act === "true" })
          });
          showToast("User status updated.");
          await renderUsers(el);
        } catch (err) { showToast(err.message, "error"); }
      });
    }
  });
}

/* 12. Audit Log (Admin) */
async function renderAudit(el) {
  const data = await apiFetch("/audit");
  el.innerHTML = `<div class="card"><h3>Audit Trail</h3><div id="audit-table"></div></div>`;
  mountDataTable(document.getElementById("audit-table"), {
    rows: data.items,
    searchPlaceholder: "Search actor, action, target...",
    searchText: (a) => `${a.entryId} ${a.username} ${a.action} ${a.targetId} ${a.details}`,
    columns: [
      { key: "id", label: "Entry", render: (a) => escapeHtml(a.entryId) },
      { key: "date", label: "Date", sortValue: (a) => a.date, render: (a) => escapeHtml(a.date) },
      { key: "user", label: "User", sortValue: (a) => a.username, render: (a) => escapeHtml(a.username) },
      { key: "action", label: "Action", sortValue: (a) => a.action, render: (a) => `<span class="badge">${escapeHtml(a.action)}</span>` },
      { key: "target", label: "Target", render: (a) => escapeHtml(a.targetId) },
      { key: "details", label: "Details", render: (a) => escapeHtml(a.details) }
    ]
  });
}

/* Bootstrap & Auth Wiring */
let pendingOldPassword = "";

async function enterApp() {
  const me = await apiFetch("/me");
  state.user = me.user;
  state.config = me.config || state.config;
  if (state.user.mustChangePassword) {
    document.getElementById("login-form").classList.add("hidden");
    document.getElementById("force-password-form").classList.remove("hidden");
    return;
  }
  document.getElementById("auth-view").classList.add("hidden");
  document.getElementById("app-shell").classList.remove("hidden");
  await navigateTo("dashboard");
}

window.addEventListener("DOMContentLoaded", async () => {
  document.getElementById("menu-toggle").onclick = () => document.getElementById("sidebar").classList.add("open");
  document.getElementById("sidebar-close").onclick = () => document.getElementById("sidebar").classList.remove("open");

  document.getElementById("login-form").onsubmit = async (e) => {
    e.preventDefault();
    document.getElementById("auth-alert").classList.add("hidden");
    const username = document.getElementById("login-username").value.trim();
    const password = document.getElementById("login-password").value;
    try {
      const res = await apiFetch("/login", { method: "POST", body: JSON.stringify({ username, password }) });
      state.token = res.token;
      pendingOldPassword = password;
      localStorage.setItem("sioms_token", state.token);
      await enterApp();
    } catch (err) {
      showAuthError(err.message);
    }
  };

  document.getElementById("force-password-form").onsubmit = async (e) => {
    e.preventDefault();
    const np = document.getElementById("force-new-pass").value;
    const cp = document.getElementById("force-confirm-pass").value;
    if (np !== cp || np === pendingOldPassword) {
      showAuthError("New passwords must match and differ from temporary password.");
      return;
    }
    try {
      await apiFetch("/change-password", {
        method: "POST",
        body: JSON.stringify({ oldPassword: pendingOldPassword, newPassword: np })
      });
      pendingOldPassword = "";
      await enterApp();
    } catch (err) {
      showAuthError(err.message);
    }
  };

  document.getElementById("logout-btn").onclick = async () => {
    try { await apiFetch("/logout", { method: "POST", body: "{}" }); } catch {}
    clearSession();
  };

  if (state.token) {
    try {
      await enterApp();
    } catch {
      clearSession();
    }
  }
});
