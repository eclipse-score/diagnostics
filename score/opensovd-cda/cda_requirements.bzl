# *******************************************************************************
# Copyright (c) 2026 Contributors to the Eclipse Foundation
#
# See the NOTICE file(s) distributed with this work for additional
# information regarding copyright ownership.
#
# This program and the accompanying materials are made available under the
# terms of the Apache License Version 2.0 which is available at
# https://www.apache.org/licenses/LICENSE-2.0
#
# SPDX-License-Identifier: Apache-2.0
# *******************************************************************************
"""Turns selected CDA requirements into S-CORE component requirements for a docs bundle.

The CDA specifies its requirements with its own Sphinx-Needs types (`req~...`). The
selected ones are rewritten as `comp_req` needs, so that `:need:` references to them
resolve wherever the docs bundle that contains them is mounted, without importing a
needs.json there.
"""

_ROLES = [":need:`", ":ref:`", ":doc:`"]

# Values of the S-CORE metamodel options that the CDA requirements do not carry. They
# match the component requirements of the CDA in docs/components/cda.
_OPTIONS = [
    ("reqtype", "Functional"),
    ("security", "YES"),
    ("safety", "QM"),
    ("status", "valid"),
    ("version", "1"),
    ("satisfied_by", "comp__classic_diagnostic_adapter"),
]

_HEADER = """\
CDA Requirements
################

Requirements of the Eclipse OpenSOVD classic diagnostic adapter (CDA) that the component
requirements of the CDA refine. They are taken from the pinned CDA sources; each one links to
its upstream requirement.
"""

def _rewrite_roles(text, ids):
    """Keeps `:need:` references to imported requirements, other references become literals.

    The CDA's other needs and documents are not part of the bundle, so a reference to them
    would not resolve.
    """
    for role in _ROLES:
        out = ""
        rest = text
        for _ in range(len(text)):
            start = rest.find(role)
            if start < 0:
                break
            end = rest.find("`", start + len(role))
            if end < 0:
                fail("unterminated %s reference in: %s" % (role, rest[start:]))
            target = rest[start + len(role):end]
            if role == ":need:`" and target in ids:
                replacement = ":need:`%s`" % ids[target]
            else:
                if target.endswith(">") and " <" in target:
                    target = target[:target.rfind(" <")]
                replacement = "``%s``" % target
            out += rest[:start] + replacement
            rest = rest[end + 1:]
        text = out + rest
    return text

def _extract(lines, upstream_id):
    """Returns the indentation, title and body lines of a CDA requirement, or None."""
    id_line = ":id: " + upstream_id
    for index, line in enumerate(lines):
        if line.strip() != id_line:
            continue
        header = lines[index - 1] if index > 0 else ""
        if not header.startswith(".. req::"):
            fail("%s is not the first option of a `.. req::` directive" % upstream_id)
        indent = line[:len(line) - len(line.lstrip())]

        # Skip the remaining options of the directive.
        body_start = index + 1
        for _ in range(len(lines)):
            if body_start < len(lines) and lines[body_start].strip().startswith(":"):
                body_start += 1
            else:
                break

        body = []
        for body_line in lines[body_start:]:
            if body_line and not body_line.startswith(" "):
                break
            body.append(body_line)
        for _ in range(len(body)):
            if body and not body[-1].strip():
                body.pop()
            else:
                break
        return struct(indent = indent, title = header[len(".. req::"):].strip(), body = body)
    return None

def _cda_requirements_impl(rctx):
    ids = rctx.attr.requirements
    sources = [(src, rctx.read(src).splitlines()) for src in rctx.attr.srcs]

    needs = []
    for upstream_id, score_id in ids.items():
        found = None
        for src, lines in sources:
            requirement = _extract(lines, upstream_id)
            if requirement:
                found = (src, requirement)
                break
        if not found:
            fail("CDA requirement %s not found in %s" % (upstream_id, [str(src) for src, _ in sources]))
        src, requirement = found

        page = src.name.removeprefix("docs/").removesuffix(".rst") + ".html"
        url = "%s/%s#%s" % (rctx.attr.docs_url, page, upstream_id)
        indent = requirement.indent
        directive = [
            ".. comp_req:: " + requirement.title,
            indent + ":id: " + score_id,
        ] + [indent + ":%s: %s" % option for option in _OPTIONS]
        body = _rewrite_roles("\n".join(requirement.body), ids)
        needs.append("\n".join(directive) + "\n" + body + "\n\n" +
                     indent + "Upstream requirement: `%s <%s>`_\n" % (upstream_id, url))

    rctx.file("docs/index.rst", _HEADER + "\n" + "\n".join(needs))

    # docs_bundle() needs a Bazel module name, which a repository rule's repository
    # lacks, so the bundle is declared in score_diagnostics.
    rctx.file("BUILD.bazel", 'exports_files(["docs/index.rst"])\n')

cda_requirements = repository_rule(
    implementation = _cda_requirements_impl,
    attrs = {
        "docs_url": attr.string(
            mandatory = True,
            doc = "Published CDA documentation, to link each requirement to its original.",
        ),
        "requirements": attr.string_dict(
            mandatory = True,
            doc = "CDA requirement IDs to import, mapped to their S-CORE need IDs.",
        ),
        "srcs": attr.label_list(
            allow_files = [".rst"],
            mandatory = True,
            doc = "CDA requirement sources to search.",
        ),
    },
)
