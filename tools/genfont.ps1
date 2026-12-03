# Genera un font LVGL (formato lv_font_fmt_txt, 4 bpp, non compresso) da un file TTF,
# usando WPF per rasterizzare i glifi. Serve a includere le lettere accentate (è, à, ì, ...)
# che i font integrati di LVGL non hanno. Non richiede Node o Python.
#
#   .\tools\genfont.ps1 -Ttf Montserrat-Medium.ttf -Size 16 -Name font_it_16 `
#       -Ranges "0x20-0x7E","0xA0-0xFF" -Fallback lv_font_montserrat_14 -Out iris\font_it_16.c
param(
  [Parameter(Mandatory)] [string]$Ttf,
  [Parameter(Mandatory)] [int]$Size,
  [Parameter(Mandatory)] [string]$Name,
  [Parameter(Mandatory)] [string[]]$Ranges,
  [Parameter(Mandatory)] [string]$Out,
  [string]$Fallback = "",
  [int]$Stroke = 0,   # contorno: allarga ogni glifo di N px (font "contorno" da mettere sotto al testo)
  [int]$Pad = 0       # aggiunge N px sopra e sotto: due font con lo stesso Pad si sovrappongono esatti
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName PresentationCore, WindowsBase

$src = @"
using System;
using System.Collections.Generic;
using System.Text;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

public static class LvFontGen {
  public static string Generate(string ttf, int size, string name, int[][] ranges, string fallback, int stroke, int pad) {
    var gt = new GlyphTypeface(new Uri(ttf));
    var bitmap = new List<byte>();
    var dsc = new StringBuilder();
    var cmaps = new StringBuilder();
    int ascent = 0, descent = 0, capH = 0, xH = 0;
    int glyphId = 1;
    dsc.AppendLine("    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 riservato */,");

    foreach (var r in ranges) {
      int start = r[0], end = r[1];
      cmaps.AppendFormat("    {{.range_start = {0}, .range_length = {1}, .glyph_id_start = {2}, .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY}},\n",
                         start, end - start + 1, glyphId);
      for (int cp = start; cp <= end; cp++, glyphId++) {
        ushort gi;
        int adv = 0, bw = 0, bh = 0, ox = 0, oy = 0;
        int index = bitmap.Count;
        if (gt.CharacterToGlyphMap.TryGetValue(cp, out gi)) {
          adv = (int)Math.Round(gt.AdvanceWidths[gi] * size * 16);
          Geometry geo = gt.GetGlyphOutline(gi, size, size);
          Rect b0 = geo.Bounds;
          if (stroke > 0 && !b0.IsEmpty) {
            var pen = new Pen(Brushes.White, 2 * stroke) { LineJoin = PenLineJoin.Round };
            geo = Geometry.Combine(geo, geo.GetWidenedPathGeometry(pen), GeometryCombineMode.Union, null);
          }
          Rect b = geo.Bounds;
          if (!b.IsEmpty && b.Width > 0 && b.Height > 0) {
            int x0 = (int)Math.Floor(b.Left), y0 = (int)Math.Floor(b.Top);
            int x1 = (int)Math.Ceiling(b.Right), y1 = (int)Math.Ceiling(b.Bottom);
            bw = x1 - x0; bh = y1 - y0; ox = x0; oy = -y1;
            var dv = new DrawingVisual();
            using (var dc = dv.RenderOpen()) {
              dc.PushTransform(new TranslateTransform(-x0, -y0));
              dc.DrawGeometry(Brushes.White, null, geo);
            }
            var rtb = new RenderTargetBitmap(bw, bh, 96, 96, PixelFormats.Pbgra32);
            rtb.Render(dv);
            var px = new byte[bw * bh * 4];
            rtb.CopyPixels(px, bw * 4, 0);
            int nib = -1;
            for (int i = 0; i < bw * bh; i++) {
              int a = (px[i * 4 + 3] + 8) / 17;   // 0..255 -> 0..15
              if (a > 15) a = 15;
              if (nib < 0) nib = a << 4; else { bitmap.Add((byte)(nib | a)); nib = -1; }
            }
            if (nib >= 0) bitmap.Add((byte)nib);
            int ay0 = (int)Math.Floor(b0.Top), ay1 = (int)Math.Ceiling(b0.Bottom);
            if (-ay0 + pad > ascent) ascent = -ay0 + pad;
            if (ay1 + pad > descent) descent = ay1 + pad;
            if (cp == 'H') capH = -ay0;
            if (cp == 'x') xH = -ay0;
          }
        } else if (cp >= 0x20) {
          Console.Error.WriteLine("  glifo mancante U+" + cp.ToString("X4"));
        }
        dsc.AppendFormat("    {{.bitmap_index = {0}, .adv_w = {1}, .box_w = {2}, .box_h = {3}, .ofs_x = {4}, .ofs_y = {5}}}, /* U+{6:X4} */\n",
                         bw > 0 ? index : 0, adv, bw, bh, ox, oy, cp);
      }
    }

    var sb = new StringBuilder();
    sb.AppendFormat("/* Font generato da tools/genfont.ps1 - {0}px, 4 bpp - NON MODIFICARE A MANO */\n", size);
    sb.AppendLine("#include <lvgl.h>\n");
    if (fallback.Length > 0) sb.AppendFormat("extern const lv_font_t {0};\n\n", fallback);
    sb.AppendLine("static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {");
    for (int i = 0; i < bitmap.Count; i++) {
      if (i % 24 == 0) sb.Append("    ");
      sb.AppendFormat("0x{0:x2},", bitmap[i]);
      if (i % 24 == 23 || i == bitmap.Count - 1) sb.Append("\n");
    }
    if (bitmap.Count == 0) sb.AppendLine("    0");
    sb.AppendLine("};\n");
    sb.AppendLine("static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {");
    sb.Append(dsc);
    sb.AppendLine("};\n");
    sb.AppendLine("static const lv_font_fmt_txt_cmap_t cmaps[] = {");
    sb.Append(cmaps);
    sb.AppendLine("};\n");
    sb.AppendFormat(@"static const lv_font_fmt_txt_dsc_t font_dsc = {{
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = {0},
    .bpp = 4,
    .kern_classes = 0,
    .bitmap_format = 0,
}};

const lv_font_t {1} = {{
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = {2},
    .base_line = {3},
#if LV_VERSION_CHECK(9, 6, 0) || LVGL_VERSION_MAJOR >= 10
    .cap_height = {4},
    .x_height = {5},
#endif
    .subpx = LV_FONT_SUBPX_NONE,
    .underline_position = -1,
    .underline_thickness = 1,
#if LV_VERSION_CHECK(9, 3, 0)
    .static_bitmap = 1,
#endif
    .dsc = &font_dsc,
    .fallback = {6},
    .user_data = NULL,
}};
", ranges.Length, name, ascent + descent, descent, capH, xH, fallback.Length > 0 ? "&" + fallback : "NULL");
    return sb.ToString();
  }
}
"@
if (-not ("LvFontGen" -as [type])) {
  Add-Type -TypeDefinition $src -ReferencedAssemblies PresentationCore, WindowsBase, System.Xaml
}

$parsed = @(foreach ($r in $Ranges) {
  $p = $r -split "-"
  $a = [Convert]::ToInt32($p[0], 16)
  $b = if ($p.Count -gt 1) { [Convert]::ToInt32($p[1], 16) } else { $a }
  , @($a, $b)
})
$ttfPath = (Resolve-Path $Ttf).Path
$code = [LvFontGen]::Generate($ttfPath, $Size, $Name, [int[][]]$parsed, $Fallback, $Stroke, $Pad)
[IO.File]::WriteAllText((Join-Path (Get-Location) $Out), $code, (New-Object Text.UTF8Encoding $false))
Write-Host "Generato $Out"
