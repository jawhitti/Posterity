using System;
using System.IO;
using System.Web.UI;
using System.Web.UI.WebControls;
using System.Storage;
using Longblog;
using WinFSFile = System.Storage.Files.File;

public class PublishPage : Page
{
    protected TextBox EntryTitle;
    protected TextBox EntryBody;
    protected FileUpload EntryImage;
    protected CheckBox SubscribersOnly;

    protected void Publish_Click(object sender, EventArgs e)
    {
        using (ItemContext ic = ItemContext.Open())
        {
            ic.UseRelationshipDataModel = true;

            Folder root = Folder.GetRootFolder(ic);
            Folder home = root.GetOneMemberWithName("LongblogWeb") as Folder;
            if (home == null)
            {
                home = new Folder(root, "LongblogWeb");
                ic.Update();
            }

            Entry entry = new Entry(home, "entry-" + DateTime.Now.Ticks);
            entry.Title = EntryTitle.Text;
            entry.Body = EntryBody.Text;
            entry.Published = DateTime.Now;
            if (SubscribersOnly.Checked) entry.Audience = "subscribers";
            ic.Update();

            if (EntryImage.HasFile)
            {
                string name = "image-" + DateTime.Now.Ticks + Path.GetExtension(EntryImage.FileName);
                byte[] bytes = new byte[EntryImage.PostedFile.ContentLength];
                EntryImage.PostedFile.InputStream.Read(bytes, 0, bytes.Length);
                WinFSFile image = new WinFSFile(home, name);
                image.DisplayName = name;
                image.Stream = bytes;
                ic.Update();

                ImageLink link = new ImageLink();
                link.Name = name;
                link.TargetItem = image;
                entry.Image.Add(link);
                ic.Update();
            }
        }
        Response.Redirect("Default.aspx");
    }
}
