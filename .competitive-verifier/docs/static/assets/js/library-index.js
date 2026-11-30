(function () {
    const searchInput = document.getElementById("library-search");
    const clearBtn = document.getElementById("library-search-clear");
    const statusEl = document.getElementById("library-search-status");
    const tocEl = document.getElementById("library-toc");
    const listEl = document.getElementById("library-list");
    const emptyEl = document.getElementById("library-empty");

    if (!searchInput || !listEl) return;

    const totalFiles = listEl.querySelectorAll("li.library-file").length;
    const tocItems = new Map();
    if (tocEl) {
        tocEl.querySelectorAll(".library-toc-item").forEach((li) => {
            if (li.dataset.group) tocItems.set(li.dataset.group, li);
        });
    }

    function isSidebarLayout() {
        return window.innerWidth >= 961 && window.innerHeight >= 540;
    }

    function applyFilter() {
        const raw = searchInput.value.trim().toLowerCase();
        const terms = raw ? raw.split(/\s+/) : [];
        if (clearBtn) clearBtn.classList.toggle("hidden", !raw);
        if (tocEl) tocEl.classList.toggle("hidden", Boolean(raw) && !isSidebarLayout());

        let visibleFiles = 0;
        listEl.querySelectorAll(".library-tree-root").forEach((root) => {
            let rootVisible = false;
            const branches = root.querySelectorAll(".library-tree-branch");
            if (branches.length > 0) {
                branches.forEach((branch) => {
                    let branchVisible = false;
                    branch.querySelectorAll("li.library-file").forEach((li) => {
                        const text = li.dataset.search || "";
                        const ok = terms.every((t) => text.includes(t));
                        li.classList.toggle("hidden", !ok);
                        if (ok) {
                            branchVisible = true;
                            visibleFiles++;
                        }
                    });
                    branch.classList.toggle("hidden", !branchVisible);
                    if (branchVisible) rootVisible = true;
                });
            } else {
                root.querySelectorAll("li.library-file").forEach((li) => {
                    const text = li.dataset.search || "";
                    const ok = terms.every((t) => text.includes(t));
                    li.classList.toggle("hidden", !ok);
                    if (ok) {
                        rootVisible = true;
                        visibleFiles++;
                    }
                });
            }
            root.classList.toggle("hidden", !rootVisible);
            const tocItem = tocItems.get(root.id);
            if (tocItem) tocItem.classList.toggle("is-dimmed", Boolean(raw) && !rootVisible);
        });

        if (emptyEl) emptyEl.classList.toggle("hidden", visibleFiles > 0);
        if (statusEl) {
            statusEl.textContent = raw
                ? `${visibleFiles} / ${totalFiles} 件表示`
                : `全 ${totalFiles} 件`;
        }
    }

    searchInput.addEventListener("input", applyFilter);
    window.addEventListener("resize", applyFilter);

    if (clearBtn) {
        clearBtn.addEventListener("click", () => {
            searchInput.value = "";
            applyFilter();
            searchInput.focus();
        });
    }

    document.addEventListener("keydown", (e) => {
        if (
            e.key === "/" &&
            document.activeElement !== searchInput &&
            !(document.activeElement && /^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName)) &&
            !e.ctrlKey &&
            !e.metaKey &&
            !e.altKey
        ) {
            e.preventDefault();
            searchInput.focus();
        } else if (e.key === "Escape" && document.activeElement === searchInput && searchInput.value) {
            searchInput.value = "";
            applyFilter();
        }
    });

    const roots = Array.from(listEl.querySelectorAll(".library-tree-root"));
    function updateActiveToc() {
        if (!tocItems.size) return;
        let currentId = null;
        for (const root of roots) {
            if (root.classList.contains("hidden")) continue;
            if (currentId === null) currentId = root.id;
            if (root.getBoundingClientRect().top <= 120) {
                currentId = root.id;
            }
        }
        tocItems.forEach((li, id) => li.classList.toggle("is-active", id === currentId));
    }

    window.addEventListener("scroll", updateActiveToc, { passive: true });
    updateActiveToc();
})();
